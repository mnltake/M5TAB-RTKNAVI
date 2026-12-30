#pragma once
#include <stdint.h>
namespace worksw {
// Fail-off: open contact is inactive immediately. A closed contact must
// remain observed continuously for the configured debounce time.
struct Debounce {
 bool active=false,waiting=false,seen=false;
 uint32_t since=0,last=0;
 void reset(){active=waiting=seen=false;since=last=0;}
 bool update(bool closed,uint32_t now,uint32_t ms){
  bool old=active;
  if(seen&&now-last>500){active=false;waiting=false;}
  seen=true;last=now;
  if(!closed){active=false;waiting=false;}
  else if(!waiting){waiting=true;since=now;active=false;}
  else if(now-since>=ms)active=true;
  return old!=active;
 }
};
}
