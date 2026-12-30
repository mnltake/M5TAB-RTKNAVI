#include "ABGeometry.h"
#include <cassert>
#include <cstdio>
using namespace abnav;
static Geo shift(Geo g,double e,double n){
  double lat=g.lat*AB_PI/180,s=sin(lat),w=sqrt(1-E2*s*s);
  double mer=A*(1-E2)/(w*w*w),prime=A/w;
  return {g.lat+n/mer*180/AB_PI,g.lon+e/(prime*cos(lat))*180/AB_PI};
}
static bool near(double a,double b){return std::abs(a-b)<.002;}
int main(){
  Geo o{35,136.9};Line l;
  assert(!l.shiftHalf(1)&&!l.zeroAt(o));
  assert(l.setA(o)&&l.setB(shift(o,0,100)));
  Geo p=shift(o,2.24,40);auto before=l.solve(p);
  assert(before.lane==1&&l.zeroAt(p));
  auto after=l.solve(p);assert(after.lane==1&&near(after.errorTravel,0)&&near(after.abOffset,before.abOffset));
  assert(l.lockAt(p));assert(l.shiftHalf(1));
  assert(near(l.solve(p).errorTravel,-1));
  assert(l.shiftHalf(-1));assert(near(l.solve(p).errorTravel,0));
  l.reverse=true;assert(l.shiftHalf(1));assert(near(l.solve(p).errorTravel,-1));
  assert(l.zeroAt(p));assert(near(l.solve(p).errorTravel,0));
  assert(l.setDouble(true)&&l.widthCm==400&&!l.locked);
  assert(l.setDouble(true)&&l.widthCm==400);
  assert(l.shiftHalf(1));assert(near(l.offsetM,.24-2));
  assert(l.setDouble(false)&&l.widthCm==200);
  l.changeWidth(100);assert(l.widthCm==300&&l.baseWidthCm==300);
  assert(l.setDouble(true)&&l.widthCm==600);l.changeWidth(50);
  assert(l.widthCm==700&&l.baseWidthCm==350);
  assert(l.setDouble(false)&&l.widthCm==350);
  l.changeWidth(1500);assert(!l.setDouble(true)&&l.widthCm==1850);
  l.newAB();assert(l.offsetM==0&&!l.hasA&&!l.reverse);
  puts("Keypad geometry: zero, shift, reverse, double/reset width and limits: PASS");
}
