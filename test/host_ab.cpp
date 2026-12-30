// Host-only validation: g++ -std=c++17 -Iinclude test/host_ab.cpp -o ab_test && ./ab_test
#include "ABGeometry.h"
#include <cassert>
#include <cstdio>
using namespace abnav;
static Geo shift(Geo g,double e,double n){
  double lat=g.lat*AB_PI/180,s=sin(lat),w=sqrt(1-E2*s*s);
  double mer=A*(1-E2)/(w*w*w), prime=A/w;
  return {g.lat+n/mer*180/AB_PI,g.lon+e/(prime*cos(lat))*180/AB_PI};
}
static bool near(double a,double b,double eps=0.002){return std::abs(a-b)<eps;}
int main(){
  const Geo origin{35,136.9};Line l;
  assert(!l.setB(shift(origin,0,100)));assert(l.setA(origin));
  assert(!l.setB(shift(origin,0,5)));assert(l.setB(shift(origin,0,100)));
  assert(near(l.length,100,.01));assert(near(l.bearing(),0,.01));assert(l.widthCm==200);
  Result r=l.solve(shift(origin,0.12,40));assert(r.valid&&r.lane==0&&near(r.errorTravel,0.12));
  r=l.solve(shift(origin,-0.12,40));assert(r.lane==0&&near(r.errorTravel,-0.12));
  r=l.solve(shift(origin,2.24,40));assert(r.lane==1&&near(r.errorTravel,0.24));
  r=l.solve(shift(origin,-4.1,40));assert(r.lane==-2&&near(r.errorTravel,-0.1));
  l.reverse=true;r=l.solve(shift(origin,2.24,40));assert(r.lane==1&&near(r.errorTravel,-0.24));
  assert(l.lockAt(shift(origin,2.24,40)));r=l.solve(shift(origin,4.1,40));assert(r.lane==1&&near(r.errorAB,2.1));
  l.changeWidth(50);assert(!l.locked&&l.widthCm==250);
  r=l.solve(shift(origin,5.2,40));assert(r.lane==2&&near(r.errorAB,0.2));
  r=l.solve(shift(origin,0,-50));assert(r.valid&&near(r.along,-50,.01));
  assert(!l.solve(shift(origin,0,6000)).valid);assert(!l.solve({-35,-43.1}).valid);
  Stored saved;saved.a=l.a;saved.b=l.b;saved.widthCm=l.widthCm;
  Line restored;assert(restore(restored,saved)&&!restored.reverse&&!restored.locked&&restored.widthCm==250);
  saved.widthCm=0;assert(!restore(restored,saved)&&restored.widthCm==250);
  Line east;assert(east.setA(origin));assert(east.setB(shift(origin,100,0)));
  r=east.solve(shift(origin,40,-0.5));assert(r.valid&&near(r.errorTravel,.5));
  r=east.solve(shift(origin,40,0.5));assert(r.valid&&near(r.errorTravel,-.5));
  Line dateline;assert(dateline.setA({0,179.9998}));assert(dateline.setB({0,-179.9998}));
  assert(near(dateline.length,44.5278,.02));
  Line bad;assert(bad.setA({0,0}));assert(!bad.setB({0,180}));assert(!bad.setA({NAN,0}));
  l.changeWidth(-99999);assert(l.widthCm==MIN_WIDTH_CM);l.changeWidth(99999);assert(l.widthCm==MAX_WIDTH_CM);
  l.newAB();assert(!l.solve(origin).valid);
  puts("AB geometry: signed offsets, nearest parallel lanes, reverse, lock, restore, field bounds, dateline: PASS");
}
