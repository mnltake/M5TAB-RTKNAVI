#include "FtdiUsb.h"
#include "GnssConfig.h"
#include <cassert>
#include <cstdio>
int main(){
 using namespace ftdi;
 assert(supported(0x0403,0x6015)&&!supported(0x0403,0x6001));
 const uint8_t cfg[]={9,2,32,0,1,1,0,0x80,50,9,4,0,0,2,0xff,0xff,0xff,0,7,5,0x81,2,64,0,0,7,5,0x02,2,64,0,0};
 Endpoints e;assert(endpoints(cfg,sizeof(cfg),e)&&e.iface==0&&e.in==0x81&&e.out==2&&e.packet==64);
 assert(!endpoints(cfg,sizeof(cfg)-1,e));
 assert(divisor(38400)==0xc04e&&divisor(115200)==0x1a&&divisor(230400)==13&&divisor(9600)==0x4138);
 assert(!validBaud(12345)&&validBaud(0)&&validBaud(921600));
 assert(control(3,38400).request==3&&control(3,38400).value==0xc04e&&control(2,38400).value==8);
 uint8_t p[68]{};p[0]=0x01;p[1]=0x60;p[2]=0xb5;p[3]=0x62;p[64]=0x01;p[65]=0x60;p[66]=0xaa;p[67]=0xbb;
 uint8_t result[68]{};unsigned n=0;assert(payload(p,sizeof(p),64,[&](uint8_t b){result[n++]=b;})==64&&n==64&&result[0]==0xb5&&result[1]==0x62&&result[62]==0xaa&&result[63]==0xbb);
 assert(payload(p,2,64,[](uint8_t){assert(false);})==0);
 using namespace gnsscfg;
 assert(keyId(2,1)==0x20910007&&keyId(3,1)==0x20910034&&keyId(4,1)==0x209100bb&&keyId(5,1)==0x209100c5);
 assert(keyId(6,1)==0x10730004&&keyId(7,1)==0x10740001&&keyId(8,1)==0x10740002);
 assert(keyId(2,2)==0x20910008&&keyId(6,2)==0x10750004&&keyId(7,2)==0x10760001);
 auto v=preset(5);auto frame=set(v,1,1);frame.bytes[6]=1;Values x;assert(decode(frame.bytes+6,frame.n-8,1,x,1)&&x==v);assert(!decode(frame.bytes+6,frame.n-8,1,x,0));
 Controller c;c.connect(0x6015,1);assert(!c.navAllowed()&&!c.apply(5));c.sent(0);uint8_t msg[70]{};memcpy(msg+40,"MOD=ZED-F9P",11);c.onMessage(10,4,msg,70);assert(c.model==Model::F9P&&c.navAllowed()&&c.queued==Step::Read);auto g=c.next();assert(get32(g.bytes+6+4+8)==0x20910007);
 c.connect(0x6015,1);c.sent(0);memset(msg,0,sizeof(msg));memcpy(msg+40,"MOD=NEO-D9C",11);c.onMessage(10,4,msg,70);assert(!c.navAllowed()&&!c.identified());
 puts("FTDI: descriptor endpoints, 3MHz divisors, vendor setup, packet status removal, UART config keys, model guard PASS");
}
