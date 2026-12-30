#include "JstClock.h"
#include "WorkHistoryData.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 using namespace jstclock;
 char b[24];int64_t sec=0;int32_t us=0;
 format(false,worklog::utcSeconds(2026,12,30,0,0,0),b,sizeof(b));assert(!strcmp(b,"--:--:--"));
 format(true,worklog::utcSeconds(2026,12,30,0,0,0),b,sizeof(b));assert(!strcmp(b,"09:00:00"));
 format(true,worklog::utcSeconds(2026,12,30,15,0,0),b,sizeof(b));assert(!strcmp(b,"00:00:00"));
 format(true,worklog::utcSeconds(2026,12,31,14,59,59),b,sizeof(b));assert(!strcmp(b,"23:59:59"));
 format(true,worklog::utcSeconds(2026,12,31,15,0,0),b,sizeof(b));assert(!strcmp(b,"00:00:00"));
 format(true,0,b,sizeof(b));assert(!strcmp(b,"--:--:--"));
 int64_t base=worklog::utcSeconds(2026,12,30,15,0,0);
 assert(splitUtc(base,-500000000,sec,us)&&sec==base-1&&us==500000);
 assert(splitUtc(base,-1000,sec,us)&&sec==base-1&&us==999999);
 assert(splitUtc(base,250000000,sec,us)&&sec==base&&us==250000);
 assert(!splitUtc(0,0,sec,us));assert(!splitUtc(base,1000000001,sec,us));
 assert(due(100));markSync(100);assert(!due(60099)&&due(60100));
 markSync(0xfffffff0);assert(!due(10));
 puts("JST clock: unsynced, +9h, midnight/year rollover, UTC nano normalization, 60s sync and millis rollover PASS");
}
