#pragma once
#include <stdint.h>
namespace worksw {
// Translate the pulled-up physical GPIO level into implement-down state.
// GPIO49: low (closed) = down. GPIO50: high (open) = down.
inline bool isDown(bool levelHigh,bool activeLow){return levelHigh!=activeLow;}
// An inactive input stops recording immediately when observed. Active input
// must remain observed continuously for the configured debounce time.
struct Debounce {
 bool active=false,waiting=false,seen=false;
 uint32_t since=0,last=0;
 void reset(){active=waiting=seen=false;since=last=0;}
 bool update(bool down,uint32_t now,uint32_t ms){
  bool old=active;
  if(seen&&now-last>500){active=false;waiting=false;}
  seen=true;last=now;
  if(!down){active=false;waiting=false;}
  else if(!waiting){waiting=true;since=now;active=false;}
  else if(now-since>=ms)active=true;
  return old!=active;
 }
};
}
