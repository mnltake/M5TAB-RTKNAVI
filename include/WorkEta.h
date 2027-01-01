#pragma once
// Effective field capacity measured from NEW covered area, not GNSS speed.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "JstClock.h"
namespace worketa {
constexpr uint32_t LearnMs=60000,StaleMs=180000;
constexpr double LearnM2=10.0;
enum class State:uint8_t { NoField, Stopped, Learning, NoFix, Stale, Ready, TooLong, Complete };
struct Estimate {
 State state=State::NoField;
 double remaining=0,rateAh=0;
 uint32_t remainingSeconds=0;
};
struct Tracker {
 double lastArea=0,baseArea=0;
 uint32_t beganAt=0,lastProgressAt=0;
 bool started=false;
 void begin(double area){
  lastArea=baseArea=area;beganAt=lastProgressAt=0;started=false;
 }
 void observe(uint32_t now,double area){
  if(!std::isfinite(area)||area<0)return;
  if(area<lastArea){begin(area);return;}
  if(area<=lastArea+1e-8)return; // overlaps / stationary samples do not add area
  if(!started){started=true;beganAt=now;baseArea=area;}
  lastArea=area;lastProgressAt=now;
 }
 Estimate estimate(uint32_t now,bool field,bool active,bool fixed,double total,double done)const{
  Estimate e;
  if(!field||!std::isfinite(total)||!std::isfinite(done)||total<=0||done<0)return e;
  e.remaining=done>=total?0:total-done;
  if(e.remaining<=1e-8){e.state=State::Complete;return e;}
  if(!active){e.state=State::Stopped;return e;}
  if(!fixed){e.state=State::NoFix;return e;}
  if(!started){e.state=State::Learning;return e;}
  if(now-lastProgressAt>=StaleMs){e.state=State::Stale;return e;}
  uint32_t elapsed=now-beganAt;
  double gain=lastArea-baseArea;
  if(elapsed<LearnMs||gain<LearnM2){e.state=State::Learning;return e;}
  // Whole wall-clock work interval since first progress includes turning and
  // short stops. Unique covered area automatically discounts overlap.
  double rate=gain/(elapsed/1000.0);
  double sec=e.remaining/rate;
  e.rateAh=rate*36; // m2/s to a/hour
  if(!std::isfinite(sec)||sec>86400){e.state=State::TooLong;return e;}
  e.remainingSeconds=uint32_t(std::ceil(sec));
  e.state=State::Ready;return e;
 }
};
inline void duration(char* out,size_t n,const Estimate& e){
 if(e.state==State::Complete){snprintf(out,n,"0min");return;}
 if(e.state==State::TooLong){snprintf(out,n,">24h");return;}
 if(e.state!=State::Ready){snprintf(out,n,"--");return;}
 uint32_t minutes=(e.remainingSeconds+59)/60;
 if(minutes>=60)snprintf(out,n,"%luh%02lumin",(unsigned long)(minutes/60),(unsigned long)(minutes%60));
 else snprintf(out,n,"%lumin",(unsigned long)minutes);
}
inline void finish(char* out,size_t n,bool synced,int64_t utc,const Estimate& e){
 if(e.state!=State::Ready||!synced||utc<1577836799LL||utc>=4102444800LL){
  snprintf(out,n,"--:--");return;
 }
 // Round up to the next minute to agree with the remaining-time display.
 int64_t end=(utc+e.remainingSeconds+59)/60*60;
 char hhmm[8];jstclock::format(true,end,hhmm,sizeof(hhmm),false);
 int64_t day=(end+jstclock::JST_OFFSET)/86400-(utc+jstclock::JST_OFFSET)/86400;
 if(day>0)snprintf(out,n,"%s+%ldd",hhmm,(long)day);
 else snprintf(out,n,"%s",hhmm);
}
}
