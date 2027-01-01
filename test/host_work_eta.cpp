#include "WorkEta.h"
#include <cassert>
#include <cmath>
#include <cstring>
int main(){
 using namespace worketa;
 Tracker t;t.begin(300);
 assert(t.estimate(0,true,true,true,1000,300).state==State::Learning);
 t.observe(1000,310);t.observe(30000,340);
 assert(t.estimate(30000,true,true,true,1000,340).state==State::Learning);
 t.observe(61000,370);
 auto e=t.estimate(61000,true,true,true,1000,370);
 assert(e.state==State::Ready&&e.remaining==630&&e.remainingSeconds==630&&fabs(e.rateAh-36)<1e-6);
 char b[24];duration(b,sizeof(b),e);assert(!strcmp(b,"11min"));
 finish(b,sizeof(b),true,1700000000,e);assert(!strcmp(b,"07:24"));
 finish(b,sizeof(b),false,1700000000,e);assert(!strcmp(b,"--:--"));
 auto turn=t.estimate(91000,true,true,true,1000,370);
 assert(turn.state==State::Ready&&turn.remainingSeconds==945); // turning included
 assert(t.estimate(91000,true,true,false,1000,370).state==State::NoFix);
 assert(t.estimate(91000,true,false,true,1000,370).state==State::Stopped);
 t.observe(120000,370);
 assert(t.estimate(241000,true,true,true,1000,370).state==State::Stale);
 t.observe(241000,400);
 assert(t.estimate(241000,true,true,true,1000,400).state==State::Ready);
 assert(t.estimate(241000,true,true,true,400,400).state==State::Complete);
 assert(t.estimate(241000,false,true,true,400,400).state==State::NoField);
 t.begin(400);assert(t.estimate(242000,true,true,true,1000,400).state==State::Learning);
 t.observe(0xffffff00u,410);t.observe(59744u,470); // millis rollover
 assert(t.estimate(59744u,true,true,true,1000,470).state==State::Ready);
 assert(t.estimate(59744u,true,true,true,100000000,470).state==State::TooLong);
 e.remainingSeconds=120;
 finish(b,sizeof(b),true,1700060340,e); // test next-day suffix with explicit 23:59 JST below
 int64_t day=1700000000/86400*86400;
 int64_t before=day+14*3600+59*60; // UTC 14:59 => JST 23:59
 finish(b,sizeof(b),true,before,e);assert(!strcmp(b,"00:01+1d"));
 puts("Work ETA: warmup, unique area, turn time, stale, no FIX, stop/resume, rollover, JST finish PASS");
}
