// Host-only validation, not firmware or a replacement for a PIO build.
// g++ -std=c++17 -Iinclude test/host_rtcm.cpp -o rtcm_test && ./rtcm_test
#include "RtcmParser.h"
#include <cassert>
#include <cstdio>
#include <vector>
static unsigned frames=0,errors=0; static uint16_t type=0;
static void onFrame(const uint8_t*p,uint16_t n) {
  ++frames; type=(p[3]<<4)|(p[4]>>4);
  assert(rtcmCrc24q(p,n-3)==((uint32_t(p[n-3])<<16)|(uint32_t(p[n-2])<<8)|p[n-1]));
}
static void onError(){++errors;}
static std::vector<uint8_t> make(size_t n,uint16_t msg) {
  std::vector<uint8_t> p(n+6,0x55);
  p[0]=0xD3;p[1]=(n>>8)&3;p[2]=n&255;p[3]=msg>>4;p[4]=msg<<4;
  uint32_t crc=rtcmCrc24q(p.data(),p.size()-3);
  p[p.size()-3]=crc>>16;p[p.size()-2]=crc>>8;p.back()=crc;
  return p;
}
int main(){
  assert(rtcmCrc24q((const uint8_t*)"123456789",9)==0xCDE703);
  RtcmParser parser(onFrame,onError);auto a=make(19,1005),b=make(1023,1077);
  for(auto c:a)parser.feed(c);
  assert(frames==1&&type==1005);
  auto bad=a;bad[7]^=1;for(auto c:bad)parser.feed(c);
  assert(errors==1&&frames==1);
  for(auto c:b)parser.feed(c);
  assert(frames==2&&type==1077);
  parser.feed(0xD3);parser.feed(0xFC);for(auto c:a)parser.feed(c);
  assert(frames==3);
  puts("RTCM CRC-24Q, bad CRC, 1023-byte payload, preamble resync: PASS");
}
