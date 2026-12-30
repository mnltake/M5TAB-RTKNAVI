#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
struct RtcmPacket {
  uint32_t arrived;
  uint16_t length;
  uint8_t bytes[1029];
};
inline uint32_t rtcmCrc24q(const uint8_t *b,size_t n){
  uint32_t c=0;
  for(size_t i=0;i<n;i++){
    c^=uint32_t(b[i])<<16;
    for(int bit=0;bit<8;bit++){
      c<<=1;
      if(c&0x1000000UL)c^=0x1864CFBUL;
    }
  }
  return c&0xFFFFFFUL;
}
class RtcmParser {
 public:
  using FrameFn=void (*)(const uint8_t*,uint16_t);
  using ErrorFn=void (*)();
  RtcmParser(FrameFn frame,ErrorFn error):frameFn(frame),errorFn(error){}
  void reset(){used=0;}
  void feed(uint8_t b){
    // Receive one candidate frame; after a bad CRC rescan all buffered bytes
    // for another plausible preamble, preserving a partial following frame.
    if(!used&&b!=0xD3)return;
    if(used>=sizeof(buf)){used=0;return;}
    buf[used++]=b;
    for(;;){
      if(used<2)return;
      if(buf[0]!=0xD3||(buf[1]&0xFC)){resync();continue;}
      if(used<3)return;
      uint16_t payloadLen=((buf[1]&3)<<8)|buf[2];
      if(payloadLen<2){resync();continue;}
      uint16_t total=payloadLen+6;
      if(used<total)return;
      uint32_t expected=(uint32_t(buf[total-3])<<16)|(uint32_t(buf[total-2])<<8)|buf[total-1];
      if(rtcmCrc24q(buf,total-3)==expected){
        frameFn(buf,total);
        size_t remain=used-total;
        memmove(buf,buf+total,remain);used=remain;
        if(!used)return;
        if(buf[0]!=0xD3)resync();
      }else{
        errorFn();resync();
      }
    }
  }
 private:
  uint8_t buf[1029];size_t used=0;
  FrameFn frameFn;ErrorFn errorFn;
  void resync(){
    size_t i=1;while(i<used&&buf[i]!=0xD3)++i;
    if(i>=used){used=0;return;}
    memmove(buf,buf+i,used-i);used-=i;
  }
};
