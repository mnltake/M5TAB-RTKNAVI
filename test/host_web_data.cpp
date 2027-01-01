#include "WebDisplayData.h"
#include <cassert>
#include <cstring>
int main(){
 using namespace webdisplay;
 fields::Result f;f.status=fields::Status::Found;f.matches=1;f.record=1;strcpy(f.lot,"TEST");
 f.map.origin={35,136.9};f.map.parts=1;f.map.count=5;f.map.starts[1]=5;
 fields::MapVertex v[]={{0,0},{2,0},{2,2},{0,2},{0,0}};
 memcpy(f.map.vertices,v,sizeof(v));
 coverage::Grid g;assert(g.load(f));Raster w;
 auto pos=heightmap::centerGeo(f.map.origin,.5,.5);
 coverage::Grid::maskSet(g.covered,0);coverage::Grid::maskSet(g.overlap,0);
 workRaster(w,g,true,pos);assert(w.bytes[0]==8&&w.bytes[1]==8&&w.length()==68);
 assert(w.bytes[4+7*8]==3&&w.bytes[4]==1&&w.bytes[2]<8&&w.bytes[3]<8);
 workRaster(w,g,false,pos);assert(w.bytes[2]==255&&w.bytes[3]==255);
 heightmap::Survey h;assert(h.select(f)&&h.start());assert(h.sample(true,pos,10,.01,1,5));
 heightRaster(w,h,10,true,pos);assert(w.length()==8&&w.bytes[4+2]==6&&w.bytes[4]==1);
 char b[64];escape(b,sizeof(b),"a\"b\\c\n");assert(!strcmp(b,"a\\\"b\\\\c\\u000a"));
 number(b,sizeof(b),NAN);assert(!strcmp(b,"null"));
 assert(stepFor(384,350)==3&&stepFor(129,128)==2);
 puts("Web data: map north-up, marker, overlap, height palette, bounded JSON PASS");
}
