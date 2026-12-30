#pragma once
#include <cstdint>
#include <cstddef>
#include <cmath>
// NAV-PVT (01 07) and NAV-HPPOSLLH (01 14).
// Call only on checksum-verified UBX payloads. Based on u-blox X20 HPG
// 2.10 interface description, NAV-PVT & NAV-HPPOSLLH.
namespace hpepoch {
constexpr uint32_t WEEK_MS=604800000u;
constexpr uint32_t GUIDANCE_MAX_AGE=600; // 3 nominal 5-Hz periods
inline uint32_t le32(const uint8_t*p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);}
inline int32_t sle32(const uint8_t*p){
  uint32_t a=le32(p);
  return a<=0x7fffffffu?int32_t(a):int32_t(int64_t(a)-4294967296LL);
}
inline int signedByte(uint8_t n){return n<128?int(n):int(n)-256;}
struct Pvt {
  bool seen=false,fix=false;
  uint32_t tow=0,stamp=0;
  double speed=NAN, course=NAN;
  bool floating=false;
  double headAcc=NAN; // NAV-PVT heading-of-motion accuracy estimate, degrees
  bool usable() const {return fix||floating;}
};
struct Hp {
  bool seen=false,valid=false;
  uint32_t tow=0,stamp=0;
  double lat=NAN,lon=NAN,h=NAN,hAcc=NAN,vAcc=NAN;
};
struct Pair {
  bool seen=false;
  Pvt pvt{};
  Hp hp{};
};
enum class Status { NoPvt, NoHp, Stale, NoFix, HpInvalid, WaitSync, Ready, ReadyFloat };
struct Epoch {
  Pvt pvt{};Hp hp{};Pair pair{};
  uint32_t pvtCount=0,hpCount=0,pairCount=0,periodMs=0;
  void reset(){*this=Epoch{};}
  static bool fresh(uint32_t now,uint32_t stamp,uint32_t maxAge){return now-stamp<maxAge;}
  // Do not refresh a repeated old iTOW. Sequential valid data at new iTOW
  // replaces the previous record; accept weekly rollover naturally by equality.
  void onPvt(const uint8_t*p,size_t len,uint32_t now){
    if(len!=92)return;
    uint32_t tow=le32(p);if(tow>=WEEK_MS)return;
    Pvt v;v.seen=true;v.tow=tow;v.stamp=pvt.seen&&pvt.tow==tow?pvt.stamp:now;
    uint8_t fixType=p[20],flags=p[21];
    const bool valid=(flags&1)&&(fixType==3||fixType==4)&&!(p[78]&1);
    v.fix=valid&&((flags>>6)==2);
    v.floating=valid&&((flags>>6)==1);
    v.speed=sle32(p+60)*0.0036;v.course=sle32(p+64)*1e-5;v.headAcc=le32(p+72)*1e-5;
    // Do not present an old FIX pair as FLOAT (or vice versa).
    if(!v.usable()||(pair.seen&&pair.pvt.fix!=v.fix))pair=Pair{};
    pvt=v;++pvtCount;match(now);
  }
  void onHp(const uint8_t*p,size_t len,uint32_t now){
    if(len!=36||p[0]!=0)return;
    uint32_t tow=le32(p+4);if(tow>=WEEK_MS)return;
    Hp v;v.seen=true;v.tow=tow;v.stamp=hp.seen&&hp.tow==tow?hp.stamp:now;
    int lonHp=signedByte(p[24]),latHp=signedByte(p[25]),heightHp=signedByte(p[26]),mslHp=signedByte(p[27]);
    v.lat=double(int64_t(sle32(p+12))*100+latHp)*1e-9;
    v.lon=double(int64_t(sle32(p+8))*100+lonHp)*1e-9;
    v.h=(double(sle32(p+20))+mslHp*0.1)*0.001;
    v.hAcc=le32(p+28)*0.0001;v.vAcc=le32(p+32)*0.0001;
    v.valid=!(p[3]&1)&&std::abs(lonHp)<=99&&std::abs(latHp)<=99&&
      std::abs(heightHp)<=9&&std::abs(mslHp)<=9&&std::abs(v.lat)<=90&&std::abs(v.lon)<=180;
    hp=v;++hpCount;if(!v.valid)pair=Pair{};match(now);
  }
  void match(uint32_t now){
    if(!pvt.seen||!hp.seen||!pvt.usable()||!hp.valid||pvt.tow!=hp.tow||
       !fresh(now,pvt.stamp,GUIDANCE_MAX_AGE)||!fresh(now,hp.stamp,GUIDANCE_MAX_AGE))return;
    if(pair.seen&&pair.pvt.tow==pvt.tow)return;
    if(pair.seen){
      uint32_t dt=(pvt.tow+WEEK_MS-pair.pvt.tow)%WEEK_MS;
      periodMs=dt>0&&dt<=10000?dt:0;
    }else periodMs=0;
    pair.seen=true;pair.pvt=pvt;pair.hp=hp;++pairCount;
  }
  Status status(uint32_t now,uint32_t maxAge=GUIDANCE_MAX_AGE)const{
    if(!pvt.seen)return Status::NoPvt;
    if(!fresh(now,pvt.stamp,maxAge))return Status::Stale;
    if(!pvt.usable())return Status::NoFix;
    if(!hp.seen)return Status::NoHp;
    if(!fresh(now,hp.stamp,maxAge))return Status::Stale;
    if(!hp.valid)return Status::HpInvalid;
    // Retain the most recent complete pair briefly while next epoch arrives.
    // Never use mismatched coordinates/status or continue through loss of FIX.
    if(!pair.seen||!fresh(now,pair.pvt.stamp,maxAge)||!fresh(now,pair.hp.stamp,maxAge))return Status::WaitSync;
    return pair.pvt.fix?Status::Ready:Status::ReadyFloat;
  }
};
}
