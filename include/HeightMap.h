#pragma once
// Independent 1 m survey grid; cells allocated in PSRAM on the Tab5.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "FieldQuery.h"
#ifdef ARDUINO
#include <esp_heap_caps.h>
#endif
namespace heightmap {
constexpr int Max=384;
struct Cell {float cm;uint16_t count;uint8_t inside;};
enum class SaveStatus:uint8_t{Idle,Queued,Saved,Failed,Busy};
struct SaveReply{uint32_t token=0;SaveStatus status=SaveStatus::Idle;char filename[96]{};};
inline Cell* allocate(size_t n){
#ifdef ARDUINO
 return static_cast<Cell*>(heap_caps_calloc(n,sizeof(Cell),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
#else
 return static_cast<Cell*>(calloc(n,sizeof(Cell)));
#endif
}
inline bool polygonContains(const fields::MapGeometry& g,abnav::Vec p){
 bool hit=false;
 for(unsigned j=0;j<g.parts;j++){
  unsigned a=g.starts[j],end=g.starts[j+1];
  for(unsigned i=a;i<end;i++){
   auto v=g.vertices[i],w=g.vertices[i+1<end?i+1:a];
   if((v.n>p.n)!=(w.n>p.n)&&p.e<v.e+(p.n-v.n)*(w.e-v.e)/(w.n-v.n))hit=!hit;
  }
 }
 return hit;
}
// Invert the same field-scale WGS84 local projection used for the map.
// Iteration corrects linearized lat/lon to the grid-center EN position.
inline abnav::Geo centerGeo(abnav::Geo o,double e,double n){
 double rad=o.lat*abnav::AB_PI/180,s=sin(rad);
 double d=1-abnav::E2*s*s;
 double m=abnav::A*(1-abnav::E2)/pow(d,1.5),r=abnav::A/sqrt(d)*cos(rad);
 double latScale=180/(abnav::AB_PI*m),lonScale=180/(abnav::AB_PI*r);
 abnav::Geo p{o.lat+n*latScale,o.lon+e*lonScale};
 for(int i=0;i<3;i++){
  auto v=abnav::local(o,p);p.lat+=(n-v.n)*latScale;p.lon+=(e-v.e)*lonScale;
 }
 if(p.lon>180)p.lon-=360;if(p.lon<-180)p.lon+=360;
 return p;
}
struct Stats{unsigned measured=0,total=0;double low=0,high=0;};
struct Survey {
 fields::MapGeometry shape{};
 Cell* cells=nullptr;
 int nx=0,ny=0;double x0=0,y0=0;
 char lot[128]{};uint32_t record=0;
 bool ready=false,needsField=false,recording=false,saving=false,unsaved=false;
 bool haveRef=false,seenTow=false;
 double reference=0;uint32_t lastTow=0;
 unsigned measured=0,total=0;
 Survey()=default;
 Survey(const Survey&)=delete;Survey& operator=(const Survey&)=delete;
 ~Survey(){free(cells);}
 const Cell& at(int x,int y)const{return cells[y*nx+x];}
 bool same(const fields::Result& f)const{
  const auto& g=f.map;
  if(!ready||record!=f.record||strcmp(lot,f.lot)||g.count!=shape.count||g.parts!=shape.parts||
    g.origin.lat!=shape.origin.lat||g.origin.lon!=shape.origin.lon)return false;
  for(unsigned i=0;i<=g.parts;i++)if(g.starts[i]!=shape.starts[i])return false;
  for(unsigned i=0;i<g.count;i++)if(g.vertices[i].e!=shape.vertices[i].e||g.vertices[i].n!=shape.vertices[i].n)return false;
  return true;
 }
 void stop(){recording=false;}
 bool select(const fields::Result& f){
  stop();needsField=true;
  if(saving||f.status!=fields::Status::Found||f.matches!=1)return false;
  const auto& g=f.map;
  if(!g.count||!g.parts||g.count>g.MaxVertices||g.parts>g.MaxParts||g.starts[0]||g.starts[g.parts]!=g.count||!abnav::coordOk(g.origin))return false;
  for(unsigned j=0;j<g.parts;j++)if(g.starts[j+1]<=g.starts[j]||g.starts[j+1]-g.starts[j]<4)return false;
  if(same(f)){needsField=false;return true;}
  if(unsaved)return false; // do not discard measurements on an SHP change
  double loE=g.vertices[0].e,hiE=loE,loN=g.vertices[0].n,hiN=loN;
  for(unsigned i=0;i<g.count;i++){
   auto v=g.vertices[i];
   if(!std::isfinite(v.e)||!std::isfinite(v.n)||hypot(v.e,v.n)>abnav::MAX_RANGE)return false;
   loE=(std::min)(loE,double(v.e));hiE=(std::max)(hiE,double(v.e));
   loN=(std::min)(loN,double(v.n));hiN=(std::max)(hiN,double(v.n));
  }
  // Align cells to integer meters of the SHP-origin local plane.
  loE=floor(loE);loN=floor(loN);
  int w=int(ceil(hiE-loE)),h=int(ceil(hiN-loN));
  if(w<1||h<1||w>Max||h>Max)return false;
  Cell* next=allocate(size_t(w)*h);if(!next)return false;
  unsigned included=0;
  // One scanline per row; same even-odd clipping rule as coverage.
  for(int y=0;y<h;y++){
   double yy=loN+y+.5,xs[fields::MapGeometry::MaxVertices];unsigned n=0;
   for(unsigned j=0;j<g.parts;j++){
    unsigned a=g.starts[j],end=g.starts[j+1];
    for(unsigned i=a;i<end;i++){
     auto p=g.vertices[i],q=g.vertices[i+1<end?i+1:a];
     if((p.n>yy)!=(q.n>yy))xs[n++]=p.e+(yy-p.n)*(q.e-p.e)/(q.n-p.n);
    }
   }
   if(n%2){free(next);return false;}
   std::sort(xs,xs+n);
   for(unsigned i=0;i<n;i+=2){
    int a=(std::max)(0,int(ceil(xs[i]-loE-.5)));
    int b=(std::min)(w,int(ceil(xs[i+1]-loE-.5)));
    for(int x=a;x<b;x++){next[y*w+x].inside=1;++included;}
   }
  }
  if(!included){free(next);return false;}
  free(cells);cells=next;shape=g;nx=w;ny=h;x0=loE;y0=loN;total=included;
  record=f.record;snprintf(lot,sizeof(lot),"%s",f.lot);
  ready=true;needsField=false;seenTow=false;measured=0;reference=0;haveRef=false;unsaved=false;return true;
 }
 bool start(){if(!ready||needsField||saving)return false;recording=true;return true;}
 bool clear(){
  if(saving)return false;
  stop();for(int i=0;i<nx*ny;i++){cells[i].count=0;cells[i].cm=0;}
  seenTow=false;measured=0;reference=0;haveRef=false;unsaved=false;return true;
 }
 bool sample(bool fixed,abnav::Geo geo,double msl,double vacc,uint32_t tow,int maxVAccCm){
  if(!recording||saving||needsField||!fixed||!abnav::coordOk(geo)||
    !std::isfinite(msl)||fabs(msl)>20000||!std::isfinite(vacc)||vacc<=0||vacc*100>maxVAccCm)return false;
  if(seenTow&&tow==lastTow)return false;
  seenTow=true;lastTow=tow;
  auto v=abnav::local(shape.origin,geo);
  // Local projection alone could fold antipodal positions onto the field;
  // reject all distant ECEF coordinates as in the coverage grid.
  auto a=abnav::ecef(shape.origin),b=abnav::ecef(geo);
  if(hypot(hypot(a.x-b.x,a.y-b.y),a.z-b.z)>abnav::MAX_RANGE)return false;
  if(v.e<x0||v.e>=x0+nx||v.n<y0||v.n>=y0+ny||!polygonContains(shape,v))return false;
  auto& c=cells[int(v.n-y0)*nx+int(v.e-x0)];
  if(!c.inside||c.count==65535)return false;
  if(!haveRef){reference=msl;haveRef=true;}
  double cm=(msl-reference)*100;
  // A discontinuity far larger than plausible field terrain is not a sample.
  if(fabs(cm)>20000)return false;
  if(!c.count)++measured;
  ++c.count;c.cm+=float((cm-c.cm)/c.count);unsaved=true;return true;
 }
 Stats stats()const{
  Stats s; s.total=total;
  for(int i=0;i<nx*ny;i++)if(cells[i].inside&&cells[i].count){
   double v=cells[i].cm;if(!s.measured)s.low=s.high=v;
   else{s.low=(std::min)(s.low,v);s.high=(std::max)(s.high,v);}++s.measured;
  }
  return s;
 }
};
inline uint16_t color(const Cell& c,int range){
 if(!c.count)return 0x8410;
 constexpr uint16_t palette[]={0x1A5F,0x2C9D,0x45BC,0x5DB5,0x4D4B,0xA6A9,0xFF83,0xFC40,0xF9C2};
 int k=int(lround(4+4*c.cm/range));k=(std::max)(0,(std::min)(8,k));return palette[k];
}
inline bool quote(FILE* f,const char* s){
 if(fputc('"',f)==EOF)return false;
 for(;*s;s++){if(*s=='"'&&fputc('"',f)==EOF)return false;if(fputc(*s,f)==EOF)return false;}
 return fputc('"',f)!=EOF;
}
inline bool writeCsv(FILE* f,const Survey& s){
 if(!f||!s.ready||!s.haveRef||!s.measured)return false;
 if(fputs("field_id,field_name,latitude,longitude,east_m,north_m,h_msl_m,relative_cm,samples,reference_msl_m,cell_m\n",f)==EOF)return false;
 for(int y=0;y<s.ny;y++)for(int x=0;x<s.nx;x++){
  auto& c=s.at(x,y);if(!c.inside||!c.count)continue;
  double e=s.x0+x+.5,n=s.y0+y+.5;
  auto p=centerGeo(s.shape.origin,e,n);
  if(fprintf(f,"%lu,",(unsigned long)s.record)<0||!quote(f,s.lot)||
     fprintf(f,",%.9f,%.9f,%.3f,%.3f,%.4f,%.2f,%u,%.4f,1\n",
     p.lat,p.lon,e,n,s.reference+c.cm/100.0,c.cm,unsigned(c.count),s.reference)<0)return false;
 }
 return !ferror(f);
}
}
