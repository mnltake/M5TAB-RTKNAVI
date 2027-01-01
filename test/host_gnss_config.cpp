#include "GnssConfig.h"
#include <cassert>
#include <cstdio>
using namespace gnsscfg;
static void model(Controller& c,const char* m){
 uint8_t p[70]{};memcpy(p,"HPG 1.50",8);snprintf(reinterpret_cast<char*>(p+40),30,"MOD=%s",m);c.onMessage(0x0a,4,p,sizeof(p));
}
static void reply(Controller& c,const Values& v,uint8_t layer){
 auto f=set(v,1);auto* p=f.bytes+6;p[0]=1;p[1]=layer;c.onMessage(6,0x8b,p,f.n-8);
}
static void ack(Controller& c,bool yes=true){uint8_t p[]={6,0x8a};c.onMessage(5,yes?1:0,p,2);}
int main(){
 assert(supported(0x1546,0x01ab)&&supported(0x1546,0x01a9)&&!supported(0x1546,0x01a8)&&!supported(0x10c4,0xea60));
 Controller c;c.connect(0x01a9);assert(!c.navAllowed()&&!c.apply(5));auto f=c.next();assert(f.n==8&&f.bytes[6]==0x0e&&f.bytes[7]==0x34);c.sent(10);model(c,"NEO-D9C");assert(!c.navAllowed()&&!c.apply(5));
 c.connect(0x01a9);c.sent(20);model(c,"ZED-F9P");assert(c.navAllowed()&&c.identified()&&c.queued==Step::Read);
 c.sent(30);auto p=preset(5);reply(c,p,0);assert(c.readValid&&!c.verified&&c.current==p&&!c.apply(1)&&!c.save(true));
 assert(c.apply(10));auto target=preset(10);f=c.next();assert(f.bytes[3]==0x8a&&f.bytes[7]==1&&target.v[0]==100&&target.v[5]==10);c.sent(40);ack(c);assert(c.queued==Step::VerifyRam);c.sent(50);reply(c,target,0);assert(c.verified&&c.readValid&&!c.save(false));assert(c.save(true));f=c.next();assert(f.bytes[7]==6);c.sent(60);ack(c);c.sent(70);reply(c,target,1);assert(c.queued==Step::VerifyFlash);c.sent(80);reply(c,target,2);assert(c.saved&&!c.busy()&&!c.save(true));
 assert(c.read());c.sent(100);reply(c,p,0);assert(c.apply(5));c.sent(110);ack(c,false);assert(!c.verified&&!c.readValid&&!c.busy());
 assert(c.read());c.sent(150);reply(c,p,0);assert(c.apply(10));c.sent(160);ack(c);c.sent(170);reply(c,p,0);assert(!c.verified&&!c.readValid);
 assert(c.read());c.sent(200);c.timeout(2401);assert(!c.busy()&&!c.readValid);
 c.connect(0x01ab);assert(c.navAllowed());c.sent(10);model(c,"ZED-X20P");assert(c.model==Model::X20P&&c.queued==Step::Read);c.disconnect();assert(!c.navAllowed()&&!c.busy());
 puts("GNSS config: PID/model guard, UBX checksums, read/apply/ACK/readback, FIX-gated save, BBR/Flash verify, NAK/mismatch/timeout PASS");
}
