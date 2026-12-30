#include "WorkSwitch.h"
#include <cassert>
#include <cstdio>
int main(){
 worksw::Debounce d;
 assert(!d.update(false,0,100)&&!d.active);
 assert(!d.update(true,10,100)&&!d.active);
 assert(!d.update(false,50,100)&&!d.active);
 assert(!d.update(true,70,100)&&!d.active);
 assert(!d.update(true,169,100)&&!d.active);
 assert(d.update(true,170,100)&&d.active);
 assert(d.update(false,171,100)&&!d.active); // immediate fail-off
 assert(!d.update(true,180,100)&&!d.active);
 assert(d.update(true,280,100)&&d.active);
 assert(d.update(true,1000,100)&&!d.active); // polling interruption
 assert(d.update(true,1100,100)&&d.active);
 d.reset();d.update(true,0xfffffff0u,100);assert(d.update(true,84,100)&&d.active);
 puts("Work switch: bounce, immediate OFF, poll gap, millis wrap PASS");
}
