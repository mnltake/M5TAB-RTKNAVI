#include "../include/RollerNeedleMath.h"
#include "../include/ABGeometry.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main(){
  using namespace roller_math;
  int32_t v=0;
  assert(target(1000,0.0,1,v)&&v==1000);
  assert(target(1000,0.01,1,v)&&v==1600);
  assert(target(1000,-0.01,1,v)&&v==400);
  assert(target(1000,0.15,1,v)&&v==10000);
  assert(target(1000,-0.15,1,v)&&v==-8000);
  assert(target(0,4.3,1,v)&&v==9000);
  assert(target(0,-4.3,1,v)&&v==-9000);
  assert(target(0,0.151,1,v)&&v==9000);
  assert(target(0,-0.151,1,v)&&v==-9000);
  assert(target(0,0.075,1,v)&&v==4500);
  assert(target(0,-0.075,1,v)&&v==-4500);
  assert(target(0,0.1,-1,v)&&v==-6000);
  assert(!target(0,std::numeric_limits<double>::quiet_NaN(),1,v));
  assert(!target(0,std::numeric_limits<double>::infinity(),1,v));
  assert(!target(0,0.1,0,v));
  assert(!target(2100000000,0.01,1,v));
  assert(centerSafe(0)&&!centerSafe(2100000000));
  assert(actualInRange(1000,10500)&&actualInRange(1000,-8500));
  assert(!actualInRange(1000,10501)&&!actualInRange(1000,-8501));
  assert(!actualInRange(-2100000000,2100000000));
  assert(speedSafe(6000)&&speedSafe(-6000)&&!speedSafe(6001)&&!speedSafe(-6001));
  assert(targetEchoOK(3000,2990)&&!targetEchoOK(3000,2989));
  assert(jogSafe(1000,2500,0)&&jogSafe(1000,3000,3000));
  assert(!jogSafe(1000,3001,0)&&!jogSafe(1000,699,0)&&!jogSafe(1000,2500,3001));
  assert(!jogVoltageOK(415)&&!jogVoltageOK(439)&&jogVoltageOK(440)&&jogVoltageOK(460));
  assert(JOG_DEG*RAW_PER_DEG==1500);
  assert(fresh(1000,501)&&!fresh(1000,300));
  assert(fresh(100,UINT32_MAX-100));
  abnav::Line l;
  assert(l.setA({35.0,137.0}));
  assert(l.setB({35.0003,137.0}));
  abnav::Geo pos{35.0001,137.000001};
  auto r=l.solve(pos);assert(r.valid);
  int32_t before=0,after=0;
  assert(target(0,r.errorTravel,1,before)&&before>0);
  l.reverse=true;r=l.solve(pos);
  assert(target(0,r.errorTravel,1,after)&&after==-before);
  assert(l.zeroAt(pos));r=l.solve(pos);
  assert(target(0,r.errorTravel,1,v)&&v==0);
  l.newAB();assert(!l.solve(pos).valid);
  std::puts("Roller angle, bounds, validity, watchdog, AB reversal and Zero: PASS");
}
