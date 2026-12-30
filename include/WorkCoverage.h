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
 bool same(fields::Result const& f)const{
  auto& g=f.map;
  if(!ready||record!=f.record||strcmp(lot,f.lot)||g.count!=shape.count||g.parts!=shape.parts||
     g.origin.lat!=shape.origin.lat||g.origin.lon!=shape.origin.lon)return false;
  for(unsigned i=0;i<=g.parts;i++)if(g.starts[i]!=shape.starts[i])return false;
  for(unsigned i=0;i<g.count;i++)if(g.vertices[i].e!=shape.vertices[i].e||g.vertices[i].n!=shape.vertices[i].n)return false;
  return true;
 }
 void pause(){recording=false;prevValid=false;}
 void clear(){pause();worked=0;profileSet=false;memset(covered,0,sizeof(covered));}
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
  int l=(std::max)(0,int(floor(((std::min)(a.e,b.e)-half-x0)/cell)));
  int r=(std::min)(nx-1,int(floor(((std::max)(a.e,b.e)+half-x0)/cell)));
  int bot=(std::max)(0,int(floor(((std::min)(a.n,b.n)-half-y0)/cell)));
  int top=(std::min)(ny-1,int(floor(((std::max)(a.n,b.n)+half-y0)/cell)));
  for(int y=bot;y<=top;y++)for(int x=l;x<=r;x++){
   if(!in(x,y)||done(x,y))continue;
   double ex=x0+(x+.5)*cell-a.e,nyy=y0+(y+.5)*cell-a.n;
   double along=ex*ux+nyy*uy;
   if(along>=0&&along<=len&&fabs(ex*uy-nyy*ux)<=half){maskSet(covered,y*nx+x);++worked;}
  }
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
}
