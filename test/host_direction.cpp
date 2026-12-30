#include "AutoDirection.h"
#include <cassert>
#include <cstdio>
int main(){
 abnav::Line l;assert(l.setA({35,136.9})&&l.setB({35.001,136.9}));
 l.offsetM=-.15;l.locked=true;l.lockedLane=2;l.setDouble(true);l.locked=true;
 abdir::Tracker t;
 uint32_t time=1000;
 auto sample=[&](double heading,double speed=3,double acc=5,bool valid=true){
  time+=200;return t.update(l,valid,time,speed,heading,acc);
 };
 assert(!sample(359));assert(!sample(1));assert(sample(0));assert(t.confirmed==1&&!l.reverse);
 // Heading perpendicular during turn; slow or poor heading cannot flip.
 for(int i=0;i<5;i++)assert(!sample(90));
 for(int i=0;i<5;i++)assert(!sample(180,.5));
 for(int i=0;i<5;i++)assert(!sample(180,3,40));
 assert(!l.reverse);
 assert(!sample(180));for(int i=0;i<10;i++)assert(!t.update(l,true,time,3,180,5));
 assert(!sample(180));assert(sample(180));assert(l.reverse&&t.confirmed==-1);
 assert(l.offsetM==-.15&&l.locked&&l.lockedLane==2&&l.widthCm==400);
 // Manual flip persists along the same physical course; next actual turn resumes auto.
 t.flip(l);assert(!l.reverse&&t.manual);
 for(int i=0;i<5;i++)assert(!sample(180));
 assert(!l.reverse&&t.manual);
 assert(!sample(0));assert(!sample(0));assert(sample(0));assert(!l.reverse&&!t.manual);
 // Interrupted evidence and large gaps are not consecutive observations.
 assert(!sample(180));assert(!sample(180));assert(!sample(180,3,5,false));
 assert(!sample(180));time+=1500;assert(!sample(180));assert(!sample(180));assert(sample(180));assert(l.reverse);
 // GPS-week rollover and stale/reconnected receiver.
 t.reset();l.reverse=false;time=hpepoch::WEEK_MS-600;
 assert(!sample(180));assert(!sample(180));time=0;assert(t.update(l,true,time,3,180,5));assert(l.reverse);
 assert(!t.update(l,false,time,0,0,5));
 time=1000;assert(!sample(0));assert(!sample(0));assert(sample(0));assert(!l.reverse);
 // A non-north reference and wrap-around.
 assert(l.setA({35,136.9})&&l.setB({35,136.901}));t.reset();time=5000;
 assert(!sample(90));assert(!sample(90));assert(sample(90));assert(!l.reverse);
 assert(!sample(270));assert(!sample(270));assert(sample(270));assert(l.reverse);
 puts("AUTO direction + D, fresh distinct epochs, slow/turn/poor accuracy, rollover, width/shift/lock: PASS");
}
