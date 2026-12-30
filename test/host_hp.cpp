// g++ -std=c++17 -Iinclude test/host_hp.cpp -o hp_test && ./hp_test
#include "UbxHpEpoch.h"
#include "ABGeometry.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace hpepoch;
static void write32(uint8_t*p,int32_t v){uint32_t u=uint32_t(v);for(int i=0;i<4;i++)p[i]=uint8_t(u>>(8*i));}
static void pvtMsg(uint8_t*p,uint32_t tow,bool fix=true){
  memset(p,0,92);write32(p,tow);p[20]=3;p[21]=fix?0x81:0x41;
  write32(p+60,1000);write32(p+64,12345000);write32(p+72,1250000);
}
static void hpMsg(uint8_t*p,uint32_t tow,bool valid=true){
  memset(p,0,36);p[3]=valid?0:1;write32(p+4,tow);
  write32(p+8,1369000000);write32(p+12,350000000);
  write32(p+20,12345);p[24]=uint8_t(-24);p[25]=37;p[27]=uint8_t(-4);
  write32(p+28,120);write32(p+32,230);
}
static bool close(double a,double b,double eps=1e-12){return std::abs(a-b)<eps;}
int main(){
  uint8_t p[92],h[36];Epoch e;
  assert(e.status(100)==Status::NoPvt);
  pvtMsg(p,10000);hpMsg(h,10000);
  e.onPvt(p,92,100);assert(e.status(100)==Status::NoHp);
  e.onHp(h,36,110);assert(e.status(110)==Status::Ready&&e.pairCount==1);
  assert(close(e.pair.hp.lat,35.000000037));assert(close(e.pair.hp.lon,136.899999976));
  assert(close(e.pair.hp.h,12.3446));assert(close(e.pair.hp.hAcc,0.012));
  assert(close(e.pair.hp.vAcc,0.023));assert(close(e.pair.pvt.speed,3.6));
  assert(close(e.pair.pvt.course,123.45,1e-9));assert(close(e.pair.pvt.headAcc,12.5,1e-9));
  // New PVT before HP: still use previous full pair, never blend epochs.
  pvtMsg(p,10200);e.onPvt(p,92,300);assert(e.status(300)==Status::Ready&&e.pair.hp.tow==10000);
  hpMsg(h,10200);e.onHp(h,36,310);assert(e.status(310)==Status::Ready&&e.pair.hp.tow==10200&&e.periodMs==200);
  // HP before PVT
  hpMsg(h,10400);e.onHp(h,36,500);assert(e.pair.hp.tow==10200);
  pvtMsg(p,10400);e.onPvt(p,92,505);assert(e.pair.hp.tow==10400);
  // FLOAT needs its own matching HP pair, not the old FIX pair.
  pvtMsg(p,10600,false);e.onPvt(p,92,700);assert(e.status(700)==Status::WaitSync&&!e.pair.seen);
  hpMsg(h,10600);e.onHp(h,36,710);assert(e.status(710)==Status::ReadyFloat);
  assert(e.pair.pvt.floating&&!e.pair.pvt.fix);
  // No carrier solution must immediately suppress even a fresh FLOAT pair.
  pvtMsg(p,10700,false);p[21]=1;e.onPvt(p,92,750);assert(e.status(750)==Status::NoFix&&!e.pair.seen);
  hpMsg(h,10700);e.onHp(h,36,760);assert(e.status(760)==Status::NoFix);
  pvtMsg(p,10800);e.onPvt(p,92,900);assert(e.status(900)==Status::WaitSync);
  hpMsg(h,10800,false);e.onHp(h,36,910);assert(e.status(910)==Status::HpInvalid);
  hpMsg(h,11000);e.onHp(h,36,1100);pvtMsg(p,11000);e.onPvt(p,92,1110);assert(e.status(1110)==Status::Ready);
  // Repeating an identical iTOW cannot refresh the pair.
  e.onHp(h,36,1550);e.onPvt(p,92,1550);assert(e.status(1710)==Status::Stale);
  // FLOAT expiry and reacquisition, no stale FLOAT or FIX promotion.
  e.reset();pvtMsg(p,12000,false);hpMsg(h,12000);e.onPvt(p,92,2000);e.onHp(h,36,2001);
  assert(e.status(2001)==Status::ReadyFloat);
  assert(e.status(2601)==Status::Stale);
  pvtMsg(p,12200,false);hpMsg(h,12200);e.onHp(h,36,2700);e.onPvt(p,92,2701);
  assert(e.status(2701)==Status::ReadyFloat);
  pvtMsg(p,12400,true);e.onPvt(p,92,2900);assert(e.status(2900)==Status::WaitSync);
  hpMsg(h,12400);e.onHp(h,36,2901);assert(e.status(2901)==Status::Ready);
  // Signed negative base & HP fragment
  e.reset();hpMsg(h,20000);write32(h+8,-1234567890);h[24]=uint8_t(-99);
  pvtMsg(p,20000);e.onHp(h,36,1800);e.onPvt(p,92,1801);
  assert(close(e.pair.hp.lon,-123.456789099));
  // Bounds and invalid lengths/version
  e.reset();e.onPvt(p,91,2000);assert(e.status(2000)==Status::NoPvt);
  e.onPvt(p,92,2000);h[0]=1;e.onHp(h,36,2001);assert(e.status(2001)==Status::NoHp);
  h[0]=0;h[24]=120;e.onHp(h,36,2002);assert(e.status(2002)==Status::HpInvalid);
  // GPS-week and millis wrap
  e.reset();pvtMsg(p,WEEK_MS-200);hpMsg(h,WEEK_MS-200);
  e.onHp(h,36,0xffffff00);e.onPvt(p,92,0xffffff10);
  assert(e.status(0x10)==Status::Ready);
  pvtMsg(p,0);hpMsg(h,0);e.onPvt(p,92,0x20);e.onHp(h,36,0x21);
  assert(e.status(0x21)==Status::Ready&&e.pair.hp.tow==0);
  // Sub-centimeter displacement survives HP conversion and AB geometry.
  abnav::Line line;line.setA({35,136.9});assert(line.setB({35.001,136.9}));
  const auto r=line.solve({35.0005,136.900000010});
  assert(r.valid&&r.errorAB>0.0008&&r.errorAB<0.0011);
  puts("HP/PVT parsing, signed HP, iTOW match/orders, FLOAT transition, invalid RTK, expiry, rollover, mm offset: PASS");
}
