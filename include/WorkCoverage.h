#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>
#include "FieldQuery.h"
#include "WorkProfile.h"
namespace coverage {
constexpr int Max=384;
struct Grid {
 uint8_t inside[(Max*Max+7)/8]{},covered[(Max*Max+7)/8]{};
 // Two recent distance windows suppress the repeated hits at adjacent GNSS samples.
 uint8_t overlap[(Max*Max+7)/8]{},recent[2][(Max*Max+7)/8]{};
 unsigned recentIndex=0;double recentDistance=0;
 bool headingValid=false;double lastUe=0,lastUn=0;
 uint32_t repeated=0,workSegments=0;
 fields::MapGeometry shape{};
 uint32_t record=0,total=0,worked=0;
 char lot[128]{};
 int nx=0,ny=0;
 double x0=0,y0=0,cell=.25;
 bool ready=false,recording=false,prevValid=false,profileSet=false;
 bool needsField=false;
 workprofile::Selection profile{};
 abnav::Vec prev{};
 uint32_t lastTow=0,lastMs=0;
 int lastWidth=0;
 static bool maskBit(const uint8_t* b,int i){return b[i/8]&(1u<<(i%8));}
 static void maskSet(uint8_t* b,int i){b[i/8]|=uint8_t(1u<<(i%8));}
 bool in(int x,int y)const{return x>=0&&y>=0&&x<nx&&y<ny&&maskBit(inside,y*nx+x);}
 bool done(int x,int y)const{return in(x,y)&&maskBit(covered,y*nx+x);}
 bool repeatedAt(int x,int y)const{return done(x,y)&&maskBit(overlap,y*nx+x);}
 int paint(int x,int y)const{return repeatedAt(x,y)?2:done(x,y)?1:0;}
 void resetRecent(){memset(recent,0,sizeof(recent));recentIndex=0;recentDistance=0;headingValid=false;}
 double overlapArea()const{return repeated*cell*cell;}
 bool same(fields::Result const& f)const{
  auto& g=f.map;
  if(!ready||record!=f.record||strcmp(lot,f.lot)||g.count!=shape.count||g.parts!=shape.parts||
     g.origin.lat!=shape.origin.lat||g.origin.lon!=shape.origin.lon)return false;
  for(unsigned i=0;i<=g.parts;i++)if(g.starts[i]!=shape.starts[i])return false;
  for(unsigned i=0;i<g.count;i++)if(g.vertices[i].e!=shape.vertices[i].e||g.vertices[i].n!=shape.vertices[i].n)return false;
  return true;
 }
 void pause(){recording=false;prevValid=false;resetRecent();}
 void clear(){pause();worked=repeated=workSegments=0;profileSet=false;memset(covered,0,sizeof(covered));memset(overlap,0,sizeof(overlap));}
 bool load(fields::Result const& f){
  pause();
  if(f.status!=fields::Status::Found||f.matches!=1||!f.map.count||!f.map.parts){needsField=true;return false;}
  if(same(f)){needsField=false;return true;}
  if(worked){needsField=true;return false;}
  ready=false;needsField=true;clear();total=0;
  const auto& g=f.map;
  if(g.count>g.MaxVertices||g.parts>g.MaxParts||g.starts[0]||g.starts[g.parts]!=g.count)return false;
  for(unsigned j=0;j<g.parts;j++)if(g.starts[j+1]<=g.starts[j]||g.starts[j+1]-g.starts[j]<4)return false;
  double minx=g.vertices[0].e,maxx=minx,miny=g.vertices[0].n,maxy=miny;
  for(unsigned i=0;i<g.count;i++){
   double x=g.vertices[i].e,y=g.vertices[i].n;
   if(!std::isfinite(x)||!std::isfinite(y))return false;
   minx=(std::min)(minx,x);maxx=(std::max)(maxx,x);miny=(std::min)(miny,y);maxy=(std::max)(maxy,y);
  }
  cell=.25;
  while((maxx-minx)/cell>Max||(maxy-miny)/cell>Max)cell*=2;
  if(cell>1||maxx<=minx||maxy<=miny)return false;
  x0=minx;y0=miny;nx=int(ceil((maxx-minx)/cell));ny=int(ceil((maxy-miny)/cell));
  if(nx<=0||ny<=0||nx>Max||ny>Max)return false;
  memset(inside,0,sizeof(inside));
  // Even-odd scanlines: holes and disjoint rings are not counted.
  for(int y=0;y<ny;y++){
   double yy=y0+(y+.5)*cell,xs[fields::MapGeometry::MaxVertices];unsigned n=0;
   for(unsigned j=0;j<g.parts;j++){
    unsigned begin=g.starts[j],end=g.starts[j+1];
    for(unsigned k=begin;k<end;k++){
     auto a=g.vertices[k],b=g.vertices[k+1<end?k+1:begin];
     if((a.n>yy)!=(b.n>yy))xs[n++]=a.e+(yy-a.n)*(b.e-a.e)/(b.n-a.n);
    }
   }
   if(n%2)return false;
   std::sort(xs,xs+n);
   for(unsigned i=0;i<n;i+=2){
    int a=(std::max)(0,int(ceil((xs[i]-x0)/cell-.5)));
    int b=(std::min)(nx,int(ceil((xs[i+1]-x0)/cell-.5)));
    for(int x=a;x<b;x++){maskSet(inside,y*nx+x);++total;}
   }
  }
  if(!total)return false;
  shape=g;record=f.record;snprintf(lot,sizeof(lot),"%s",f.lot);
  ready=true;needsField=false;return true;
 }
 bool start(workprofile::Selection s){
  if(!ready||needsField||!workprofile::valid(s))return false;
  if(profileSet&&(s.machine!=profile.machine||s.operation!=profile.operation))return false;
  profile=s;profileSet=true;recording=true;prevValid=false;return true;
 }
 double area()const{return worked*cell*cell;}
 double fieldArea()const{return total*cell*cell;}
 double percent()const{return total?100.0*worked/total:0;}
 bool contains(abnav::Vec p)const{
  if(!ready||!std::isfinite(p.e)||!std::isfinite(p.n)||p.e<x0||p.n<y0||p.e>=x0+nx*cell||p.n>=y0+ny*cell)return false;
  // Exact center-position polygon membership as well as grid membership.
  // The mask itself still approximates area at cell-center resolution.
  if(!in(int((p.e-x0)/cell),int((p.n-y0)/cell)))return false;
  bool hit=false;
  for(unsigned j=0;j<shape.parts;j++){
   unsigned start=shape.starts[j],end=shape.starts[j+1];
   for(unsigned k=start;k<end;k++){
    auto a=shape.vertices[k],b=shape.vertices[k+1<end?k+1:start];
    if((a.n>p.n)!=(b.n>p.n)&&p.e<a.e+(p.n-a.n)*(b.e-a.e)/(b.n-a.n))hit=!hit;
   }
  }
  return hit;
 }
 void segment(abnav::Vec a,abnav::Vec b,int widthCm){
  double dx=b.e-a.e,dy=b.n-a.n,len=hypot(dx,dy);
  if(len<.02||len>6||!abnav::widthOk(widthCm))return;
  double ux=dx/len,uy=dy/len,half=widthCm*.005;
  // A deliberate reversal is a new traversal, even before the distance
  // windows expire. Ignore tiny/noisy steps for direction detection.
  if(len>=.15){
   if(headingValid&&ux*lastUe+uy*lastUn<-.75)resetRecent();
   headingValid=true;lastUe=ux;lastUn=uy;
  }
  bool touched=false;
  int l=(std::max)(0,int(floor(((std::min)(a.e,b.e)-half-x0)/cell)));
  int r=(std::min)(nx-1,int(floor(((std::max)(a.e,b.e)+half-x0)/cell)));
  int bot=(std::max)(0,int(floor(((std::min)(a.n,b.n)-half-y0)/cell)));
  int top=(std::min)(ny-1,int(floor(((std::max)(a.n,b.n)+half-y0)/cell)));
  for(int y=bot;y<=top;y++)for(int x=l;x<=r;x++){
   if(!in(x,y))continue;
   double ex=x0+(x+.5)*cell-a.e,nyy=y0+(y+.5)*cell-a.n;
   double along=ex*ux+nyy*uy;
   if(along>=0&&along<=len&&fabs(ex*uy-nyy*ux)<=half){
    int i=y*nx+x;touched=true;
    if(!maskBit(covered,i)){maskSet(covered,i);++worked;}
    else if(!maskBit(recent[0],i)&&!maskBit(recent[1],i)&&!maskBit(overlap,i)){
     maskSet(overlap,i);++repeated;
    }
    maskSet(recent[recentIndex],i);
   }
  }
  if(touched)++workSegments;
  recentDistance+=len;
  if(recentDistance>=2.0){recentIndex^=1;memset(recent[recentIndex],0,sizeof(recent[recentIndex]));recentDistance=0;}
 }
 void sample(bool fixed,abnav::Geo pos,uint32_t tow,uint32_t ms,double speed,int width,workprofile::Selection s){
  if(!recording)return;
  if(s.machine!=profile.machine||s.operation!=profile.operation){pause();return;}
  if(!fixed||!abnav::coordOk(pos)||!std::isfinite(speed)||speed<.3||!abnav::widthOk(width)){prevValid=false;return;}
  auto o=abnav::ecef(shape.origin),q=abnav::ecef(pos);
  if(hypot(hypot(q.x-o.x,q.y-o.y),q.z-o.z)>abnav::MAX_RANGE){prevValid=false;return;}
  auto v=abnav::local(shape.origin,pos);
  if(!contains(v)){prevValid=false;return;}
  if(prevValid&&tow==lastTow)return;
  uint32_t dt=tow>=lastTow?tow-lastTow:604800000u-lastTow+tow;
  if(prevValid&&dt<=1000&&ms-lastMs<=1200&&lastWidth==width){
   double maxStep=(std::min)(6.0,(std::max)(0.6,speed/3.6*dt/1000.0+0.6));
   if(hypot(v.e-prev.e,v.n-prev.n)<=maxStep)segment(prev,v,width);
  }
  prev=v;lastTow=tow;lastMs=ms;lastWidth=width;prevValid=true;
 }
};
// Field-scale projection of the guidance passes into the map's EN plane.
// The sign and pitch match Line::solve: right of A->B is positive.
struct PassFrame {
 abnav::Vec a{};
 double ue=0,un=0,width=0,shift=0;
 int first=0,last=-1;
 bool init(const fields::MapGeometry& g,const abnav::Line& ab){
  if(!g.count||!ab.hasA||!ab.hasB||!abnav::widthOk(ab.widthCm)||
     !abnav::coordOk(ab.a)||!abnav::coordOk(ab.b)||!std::isfinite(ab.offsetM))return false;
  a=abnav::local(g.origin,ab.a);auto b=abnav::local(g.origin,ab.b);
  double len=hypot(b.e-a.e,b.n-a.n);
  if(!std::isfinite(len)||len<abnav::MIN_AB*.99)return false;
  ue=(b.e-a.e)/len;un=(b.n-a.n)/len;
  width=ab.widthCm*.01;shift=ab.offsetM;
  double lo=across(g.vertices[0]),hi=lo;
  for(unsigned i=1;i<g.count;i++){
   double v=across(g.vertices[i]);lo=(std::min)(lo,v);hi=(std::max)(hi,v);
  }
  double low=ceil((lo-shift)/width),high=floor((hi-shift)/width);
  if(!std::isfinite(low)||!std::isfinite(high)||low<-1000000||high>1000000||low>high)return false;
  first=int(low);last=int(high);return true;
 }
 double across(fields::MapVertex p)const{return (p.e-a.e)*un-(p.n-a.n)*ue;}
 double along(fields::MapVertex p)const{return (p.e-a.e)*ue+(p.n-a.n)*un;}
 abnav::Vec point(double t,double v)const{return {a.e+t*ue+v*un,a.n+t*un-v*ue};}
 int stride(double pixelsPerMeter)const{
  // Avoid filling the map with overlapping lines at subpixel spacing.
  return (std::max)(1,int(ceil(3.0/(width*pixelsPerMeter))));
 }
 struct Count{int total=0,number=0;};
 Count count(const fields::MapGeometry& g,bool valid,int selected)const{
  Count c;
  for(int k=first;k<=last;k++){
   bool intersects=false;segments(g,k,[&](abnav::Vec,abnav::Vec){intersects=true;});
   if(intersects){++c.total;if(valid&&k==selected)c.number=c.total;}
  }
  return c;
 }
 template<class Emit>
 void segments(const fields::MapGeometry& g,int lane,Emit emit)const{
  if(lane<first||lane>last)return;
  double v=shift+lane*width;
  double ts[fields::MapGeometry::MaxVertices];unsigned n=0;
  // Half-open edge crossings; pairing sorted intersections respects holes
  // and disjoint or concave polygons, independent of ring winding.
  for(unsigned j=0;j<g.parts;j++){
   unsigned begin=g.starts[j],end=g.starts[j+1];
   for(unsigned i=begin;i<end;i++){
    auto p=g.vertices[i],q=g.vertices[i+1<end?i+1:begin];
    double pv=across(p),qv=across(q);
    if((pv>v)!=(qv>v))ts[n++]=along(p)+(v-pv)*(along(q)-along(p))/(qv-pv);
   }
  }
  if(n%2)return;
  std::sort(ts,ts+n);
  for(unsigned i=0;i<n;i+=2)if(ts[i+1]-ts[i]>1e-6)emit(point(ts[i],v),point(ts[i+1],v));
 }
};

}


