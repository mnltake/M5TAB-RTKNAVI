#pragma once
#include <stdint.h>
#include <stddef.h>
namespace ftdi {
inline bool supported(uint16_t vid,uint16_t pid){return vid==0x0403&&pid==0x6015;}
constexpr unsigned baudRates[]={38400,115200,230400,9600,57600,460800,921600,19200};
constexpr unsigned BaudCount=sizeof(baudRates)/sizeof(baudRates[0]);
inline bool validBaud(unsigned n){if(!n)return true;for(auto b:baudRates)if(b==n)return true;return false;}
struct Endpoints{uint8_t iface=0,in=0,out=0;uint16_t packet=0;};
inline bool endpoints(const uint8_t* d,size_t len,Endpoints& out){
 if(len<9||d[1]!=2)return false;size_t total=uint16_t(d[2])|(uint16_t(d[3])<<8);if(total>len||total<9)return false;
 Endpoints e{};bool match=false;
 for(size_t pos=0;pos+2<=total;){unsigned n=d[pos],type=d[pos+1];if(n<2||pos+n>total)return false;
  if(type==4){if(match&&e.in&&e.out&&e.packet==64){out=e;return true;}e={};match=n>=9&&d[pos+3]==0&&d[pos+5]==0xff;if(match)e.iface=d[pos+2];}
  else if(match&&type==5&&n>=7&&(d[pos+3]&3)==2){uint8_t ep=d[pos+2];uint16_t packet=uint16_t(d[pos+4])|(uint16_t(d[pos+5])<<8);
   if(packet!=64)return false;if(ep&0x80){e.in=ep;e.packet=packet;}else e.out=ep;
  }pos+=n;
 }if(match&&e.in&&e.out&&e.packet==64){out=e;return true;}return false;
}
// FT-X / FT232R 3 MHz divisor in eighths; fractional-code lookup per FTDI AN232B-05.
inline uint32_t divisor(unsigned baud){if(!baud||!validBaud(baud))return 0;
 constexpr uint8_t frac[]={0,3,2,4,1,5,6,7};uint32_t d=(24000000u+baud/2)/baud;return (d>>3)|(uint32_t(frac[d&7])<<14);
}
struct Control{uint8_t request;uint16_t value,index;};
constexpr unsigned ControlCount=7;
inline Control control(unsigned step,unsigned baud){
 switch(step){
 case 0:return {0,0,0}; // reset FTDI SIO, not GNSS
 case 1:return {2,0,0}; // no hardware/software flow control
 case 2:return {4,8,0}; // 8N1
 case 3:{auto d=divisor(baud);return {3,uint16_t(d),uint16_t(d>>16)};}
 case 4:return {9,2,0}; // latency 2ms
 case 5:return {0,1,0}; // purge bridge RX
 default:return {0,2,0}; // purge bridge TX
 }
}
// Every full-speed USB IN packet starts with two FTDI status bytes.
template<class Emit> inline unsigned payload(const uint8_t* p,size_t n,unsigned packet,Emit emit){
 if(packet<2)return 0;unsigned count=0;for(size_t off=0;off<n;off+=packet){size_t end=off+packet;if(end>n)end=n;for(size_t i=off+2;i<end;i++){emit(p[i]);++count;}}return count;
}
}
