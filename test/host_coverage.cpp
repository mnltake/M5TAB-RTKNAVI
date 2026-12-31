#include <cassert>
#include <cstdio>
// Arduino.h defines this macro; reproduce the target build environment.
#define bit(b) (1UL << (b))
#include "WorkCoverage.h"
static_assert(bit(3)==8,"Arduino bit macro remains usable");
static fields::Result rectangle(){
 fields::Result f;f.status=fields::Status::Found;f.matches=1;f.record=19;strcpy(f.lot,"Test");
 f.map.origin={35,136.9};f.map.parts=2;f.map.count=10;
 f.map.starts[0]=0;f.map.starts[1]=5;f.map.starts[2]=10;
 fields::MapVertex v[]={{0,0},{20,0},{20,10},{0,10},{0,0},{8,4},{12,4},{12,6},{8,6},{8,4}};
 memcpy(f.map.vertices,v,sizeof(v));return f;
}
static coverage::Grid g;
static abnav::Geo geo(double e,double n){
 return {35+n/110940.0,136.9+e/91288.0};
}
int main(){
 auto f=rectangle();assert(g.load(f));assert(g.cell==.25);
 assert(g.fieldArea()==192);assert(!g.contains({10,5}));assert(g.contains({2,2}));assert(!g.contains({21,2}));
 assert(g.start({}));
 // 2m wide swath, 6m long. Repeating the same pass cannot increase area.
 g.segment({1,2},{7,2},200);assert(g.area()==12&&g.overlapArea()==0);
 g.segment({7,2},{1,2},200);assert(g.area()==12&&g.overlapArea()==12);
 g.segment({1,2},{7,2},200);assert(g.overlapArea()==12);
 // Swath clips to hole and boundary.
 g.segment({7,5},{13,5},200);assert(g.area()==16);
 g.segment({1,.5},{7,.5},200);assert(g.area()==22);
 assert(g.percent()<=100);
 assert(g.load(f)&&g.area()==22&&!g.recording);
 auto changed=f;changed.record++;assert(!g.load(changed)&&g.area()==22&&!g.start({}));
 g.clear();assert(g.overlapArea()==0);assert(g.load(changed));assert(g.start({}));
 g.sample(true,geo(2,2),100,100,3.6,200,{});
 assert(g.prevValid);g.sample(true,geo(2.2,2),300,300,3.6,200,{});
 assert(g.worked>0);auto before=g.worked;
 g.sample(true,geo(3,2),300,400,3.6,200,{});assert(g.worked==before);
 g.sample(false,geo(3,2),500,500,3.6,200,{});assert(!g.prevValid);
 g.sample(true,geo(6,2),700,700,3.6,200,{});assert(g.worked==before);
 g.sample(true,geo(7,2),3000,3000,3.6,200,{});assert(g.worked==before);
 g.sample(true,geo(17,2),3200,3200,3.6,200,{});assert(g.worked==before);
 g.sample(true,geo(17.2,2),3400,3400,3.6,200,{workprofile::YanmarWheel,workprofile::Till2});assert(!g.recording);
 assert(!g.start({workprofile::YanmarWheel,workprofile::Till2}));
 g.clear();assert(g.start({workprofile::YanmarWheel,workprofile::Till2}));
 // Adjacent/repeated short GNSS swaths in one continuous run must not
 // count as double work. Resuming a new sweep does count the repeated area.
 g.clear();assert(g.start({}));
 g.segment({1,2},{2,2},200);g.segment({1.9,2},{3,2},200);
 assert(g.overlapArea()==0);
 g.pause();assert(g.start({}));g.segment({1,2},{3,2},200);
 assert(g.overlapArea()>0&&g.overlapArea()<=g.area());
 puts("Coverage grid / hole / clipping / dedup / FIX / gaps / jump / profile PASS");
}

