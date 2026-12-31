#pragma once
// Display only: the system clock remains UTC for TLS and InfluxDB timestamps.
#include <stdint.h>
#include <stddef.h>
#include <cstdio>
#include <ctime>
namespace jstclock {
constexpr int64_t JST_OFFSET=9*3600;
// u-blox NAV-PVT nano may be negative. Normalize the subsecond field for settimeofday.
inline bool splitUtc(int64_t sec,int32_t nano,int64_t& seconds,int32_t& micros){
 if(sec<1577836800LL||sec>=4102444800LL||nano< -1000000000||nano>1000000000)return false;
 int64_t us=sec*1000000LL+int64_t(nano)/1000;
 seconds=us/1000000LL;int64_t remainder=us%1000000LL;
 if(remainder<0){--seconds;remainder+=1000000LL;}
 micros=int32_t(remainder);return true;
}
// Uptime alone is not a wall clock; only show time after successful GNSS sync.
static bool synced=false;
static uint32_t syncAt=0;
inline bool due(uint32_t now){return !synced||uint32_t(now-syncAt)>=60000;}
inline void markSync(uint32_t now){synced=true;syncAt=now;}
inline void format(bool valid,int64_t utc,char* out,size_t size,bool showSeconds=true){
 if(!out||!size)return;
 if(!valid||utc<1577836799LL||utc>=4102444800LL){snprintf(out,size,"%s",showSeconds?"--:--:--":"--:--");return;}
 int64_t local=utc+JST_OFFSET;
 time_t t=static_cast<time_t>(local);
 if(static_cast<int64_t>(t)!=local){snprintf(out,size,"%s",showSeconds?"--:--:--":"--:--");return;}
 struct tm jp{};
 if(!gmtime_r(&t,&jp)){snprintf(out,size,"%s",showSeconds?"--:--:--":"--:--");return;}
 if(showSeconds)snprintf(out,size,"%02d:%02d:%02d",jp.tm_hour,jp.tm_min,jp.tm_sec);
 else snprintf(out,size,"%02d:%02d",jp.tm_hour,jp.tm_min);
}
inline void display(char* out,size_t size,bool showSeconds=true){
 format(synced,static_cast<int64_t>(time(nullptr)),out,size,showSeconds);
}
}
