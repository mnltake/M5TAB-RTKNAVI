#pragma once
// Compact, north-up, display-only raster snapshots. Source maps remain unchanged.
#include "WorkCoverage.h"
#include "HeightMap.h"
#include <cmath>
#include <cstdio>
#include <cstring>
namespace webdisplay {
constexpr int Dim=128;
struct Raster {
 // Header: width, height, position x, position y (255=absent), then pixels.
 uint8_t bytes[4+Dim*Dim]{};
 size_t length()const{return 4+size_t(bytes[0])*bytes[1];}
 void reset(){bytes[0]=bytes[1]=0;bytes[2]=bytes[3]=255;}
};
inline int stepFor(int nx,int ny){return (std::max)(1,((std::max)(nx,ny)+Dim-1)/Dim);}
inline void marker(Raster& out,int nx,int ny,int step,double x,double y,bool valid){
 if(valid&&std::isfinite(x)&&std::isfinite(y)&&x>=0&&x<nx&&y>=0&&y<ny){
  out.bytes[2]=uint8_t(int(x)/step);
  out.bytes[3]=uint8_t(out.bytes[1]-1-int(y)/step);
 }
}
inline void workRaster(Raster& out,const coverage::Grid& g,bool fixed,abnav::Geo pos){
 out.reset();if(!g.ready||g.nx<=0||g.ny<=0||g.cell<=0)return;
 int k=stepFor(g.nx,g.ny),w=(g.nx+k-1)/k,h=(g.ny+k-1)/k;
 out.bytes[0]=w;out.bytes[1]=h;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  uint8_t code=0;
  for(int j=y*k;j<(std::min)(g.ny,(y+1)*k);j++)
   for(int i=x*k;i<(std::min)(g.nx,(x+1)*k);i++)
    if(g.in(i,j))code=(std::max)(code,uint8_t(1+g.paint(i,j)));
  out.bytes[4+(h-1-y)*w+x]=code;
 }
 if(fixed&&!g.needsField&&abnav::coordOk(pos)){
  auto v=abnav::local(g.shape.origin,pos);
  marker(out,g.nx,g.ny,k,(v.e-g.x0)/g.cell,(v.n-g.y0)/g.cell,true);
 }
}
inline void heightRaster(Raster& out,const heightmap::Survey& g,int range,bool fixed,abnav::Geo pos){
 out.reset();if(!g.ready||g.nx<=0||g.ny<=0||range<=0)return;
 int k=stepFor(g.nx,g.ny),w=(g.nx+k-1)/k,h=(g.ny+k-1)/k;
 out.bytes[0]=w;out.bytes[1]=h;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  bool inside=false;double sum=0;unsigned n=0;
  for(int j=y*k;j<(std::min)(g.ny,(y+1)*k);j++)
   for(int i=x*k;i<(std::min)(g.nx,(x+1)*k);i++){
    const auto& c=g.at(i,j);if(!c.inside)continue;
    inside=true;if(c.count){sum+=c.cm;++n;}
   }
  int band=n?int(lround(4+4*sum/n/range)):0;
  uint8_t code=n?uint8_t(2+(std::max)(0,(std::min)(8,band))):inside?1:0;
  out.bytes[4+(h-1-y)*w+x]=code;
 }
 if(fixed&&!g.needsField&&abnav::coordOk(pos)){
  auto v=abnav::local(g.shape.origin,pos);
  marker(out,g.nx,g.ny,k,v.e-g.x0,v.n-g.y0,true);
 }
}
// JSON string contents only: bounded escaping and no secrets.
// UTF-8 labels are passed through unchanged; browser uses textContent.
inline void escape(char* out,size_t n,const char* in){
 if(!n)return;
 size_t i=0;
 for(;*in;in++){
  unsigned char c=*in;
  if(c=='"'||c=='\\'){if(i+2>=n)break;out[i++]='\\';out[i++]=char(c);}
  else if(c<32){if(i+6>=n)break;snprintf(out+i,n-i,"\\u%04x",unsigned(c));i+=6;}
  else{if(i+1>=n)break;out[i++]=char(c);}
 }
 out[i]=0;
}
inline void number(char* out,size_t n,double v,int decimals=2){
 if(!std::isfinite(v))snprintf(out,n,"null");
 else snprintf(out,n,"%.*f",decimals,v);
}
}
