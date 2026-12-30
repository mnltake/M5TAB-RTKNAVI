#include "AnalogMeter.h"
#include <cassert>
#include <limits>
#include <cstdio>
int main(){
  using namespace abmeter;
  auto v=reading(true,.16);
  assert(v.valid&&!v.over&&!v.center&&std::abs(v.angle-43.2)<1e-9);
  char b[40];number(b,sizeof(b),v);assert(!strcmp(b,"+16 cm"));
  v=reading(true,-.16);assert(v.angle<0);number(b,sizeof(b),v);assert(!strcmp(b,"-16 cm"));
  v=reading(true,0);assert(v.center&&v.angle==0);
  number(b,sizeof(b),reading(true,0.0049));assert(!strcmp(b,"0 cm"));
  number(b,sizeof(b),reading(true,-0.0051));assert(!strcmp(b,"-1 cm"));
  number(b,sizeof(b),reading(true,0.126));assert(!strcmp(b,"+13 cm"));
  number(b,sizeof(b),reading(true,12.345));assert(!strcmp(b,"+1235 cm"));
  assert(reading(true,.02).center&&!reading(true,.021).center);
  v=reading(true,.50);assert(!v.over&&v.angle==135);
  v=reading(true,-.50);assert(!v.over&&v.angle==-135);
  v=reading(true,1.23);assert(v.over&&v.angle==135);number(b,sizeof(b),v);assert(!strcmp(b,"+123 cm"));
  v=reading(true,-1.23);assert(v.over&&v.angle==-135);
  v=reading(false,0);assert(!v.valid);number(b,sizeof(b),v);assert(!strcmp(b,"-- cm"));
  assert(!reading(true,std::numeric_limits<double>::quiet_NaN()).valid);
  auto p=polar(100,100,60,0);assert(p.x==100&&p.y==40);
  p=polar(100,100,60,90);assert(p.x==160&&p.y==100);
  p=polar(100,100,60,-90);assert(p.x==40&&p.y==100);
  auto normal=layout(false),full=layout(true);
  assert(normal.w==580&&normal.h==418);
  assert(full.w==700&&full.h==700&&full.scale>normal.scale);
  assert(full.x>=0&&full.y>=0&&full.x+full.w<=1280&&full.y+full.h<=720);
  assert(meterTap(640,310)&&meterTap(338,65)&&meterTap(941,529));
  assert(!meterTap(640,540)&&!meterTap(1100,20)&&!meterTap(942,310));
  puts("Analog meter and fullscreen layout tests passed");
}
