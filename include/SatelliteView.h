#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

// Keep raw NMEA PRNs and UBX SV IDs separate; don't assume all NMEA
// numbering variants are identical. NAV-SAT takes precedence while fresh.
enum Constellation : uint8_t { GPS, SBAS, GAL, BDS, IMES, QZSS, GLO, NAVIC, OTHER };
struct Sat {
  uint8_t system=OTHER;
  uint16_t id=0;
  int16_t az=-1;
  int8_t el=-1, cno=-1;
  bool used=false, present=false;
  uint32_t timestamp=0;
};
struct SatelliteView {
  static constexpr size_t CAP=256;
  static constexpr uint32_t STALE_MS=10000;
  Sat nmea[CAP]{}, ubx[CAP]{};
  bool navSatSeen=false;
  uint32_t navSatAt=0;
  void reset(){ for(auto &s:nmea)s=Sat{};for(auto &s:ubx)s=Sat{};navSatSeen=false;navSatAt=0; }
  static bool fresh(const Sat&s,uint32_t now){return s.present&&now-s.timestamp<STALE_MS;}
  static int integer(const char *s,int low,int high,int fallback=-1){
    if(!s||!*s)return fallback;
    char *end=nullptr;long v=strtol(s,&end,10);
    return *end==0&&v>=low&&v<=high?int(v):fallback;
  }
  static uint8_t talker(const char *s,int id){
    if(!strncmp(s,"$GP",3))return id>=33&&id<=64?SBAS:GPS;
    if(!strncmp(s,"$GL",3))return GLO;
    if(!strncmp(s,"$GA",3))return GAL;
    if(!strncmp(s,"$GB",3)||!strncmp(s,"$BD",3))return BDS;
    if(!strncmp(s,"$GQ",3)||!strncmp(s,"$QZ",3))return QZSS;
    if(!strncmp(s,"$GI",3))return NAVIC;
    if(!strncmp(s,"$GN",3)){
      if(id>=1&&id<=32)return GPS;
      if(id>=33&&id<=64)return SBAS;
      if(id>=65&&id<=96)return GLO;
      if(id>=193&&id<=202)return QZSS;
      if(id>=301&&id<=336)return GAL;
      if(id>=401&&id<=414)return NAVIC;
      // GN talker can have ambiguous constellation identifiers.
    }
    return OTHER;
  }
  // Per-satellite strongest C/N0 in the current observation window:
  // multi-signal GSV can repeat the same PRN. Reset maximum periodically.
  void gsv(char *const*f,size_t n,uint32_t now){
    if(n<4||integer(f[1],1,99)<0||integer(f[2],1,99)<0)return;
    for(size_t i=4;i+3<n;i+=4){
      int id=integer(f[i],1,999);if(id<0)continue;
      uint8_t sys=talker(f[0],id);
      Sat *slot=nullptr,*freeSlot=nullptr;
      for(auto&s:nmea){
        if(s.present&&s.system==sys&&s.id==id){slot=&s;break;}
        if(!freeSlot&&!fresh(s,now))freeSlot=&s;
      }
      if(!slot)slot=freeSlot;
      if(!slot)continue;
      int c=integer(f[i+3],0,99), el=integer(f[i+1],0,90),az=integer(f[i+2],0,359);
      bool same=fresh(*slot,now)&&slot->id==id&&slot->system==sys;
      // Group multiple signal sentences within one second, otherwise start new observation.
      if(same&&now-slot->timestamp<1500){
        if(c<slot->cno)c=slot->cno;
        if(el<0)el=slot->el;
        if(az<0)az=slot->az;
        // Timestamp tracks the beginning of the aggregation interval.
      }else{slot->timestamp=now;}
      slot->system=sys;slot->id=id;slot->el=el;slot->az=az;slot->cno=c;
      slot->present=true;slot->used=false;
    }
  }
  bool navSat(const uint8_t*p,size_t len,uint32_t now){
    if(len<8||p[4]!=1||len!=8+size_t(p[5])*12)return false;
    for(auto&s:ubx)s=Sat{};
    for(size_t i=0;i<p[5]&&i<CAP;i++){
      const uint8_t*q=p+8+i*12;
      Sat&s=ubx[i];s.system=q[0]<=NAVIC?q[0]:uint8_t(OTHER);s.id=q[1];s.cno=q[2];
      int el=int8_t(q[3]),az=int16_t(uint16_t(q[4])|(uint16_t(q[5])<<8));
      s.el=el>=0&&el<=90?el:-1;s.az=az>=0&&az<=359?az:-1;
      s.used=(q[8]&8)!=0;s.present=true;s.timestamp=now;
    }
    navSatAt=now;navSatSeen=true;return true;
  }
  bool preferUbx(uint32_t now)const{return navSatSeen&&now-navSatAt<STALE_MS;}
  size_t snapshot(Sat*out,uint32_t now)const{
    size_t n=0;const Sat*src=preferUbx(now)?ubx:nmea;
    for(size_t i=0;i<CAP;i++)if(fresh(src[i],now))out[n++]=src[i];
    return n;
  }
};
struct FixTime {
  uint64_t receivedMs=0,fixedMs=0;
  uint32_t last=0;
  bool started=false,lastFresh=false,lastFix=false;
  void sample(uint32_t now,bool fresh,bool fixed){
    uint32_t dt=now-last;
    if(started&&lastFresh&&dt<=1000){receivedMs+=dt;if(lastFix)fixedMs+=dt;}
    started=true;last=now;lastFresh=fresh;lastFix=fixed;
  }
  double rate()const{return receivedMs?100.0*double(fixedMs)/double(receivedMs):0.0;}
};
