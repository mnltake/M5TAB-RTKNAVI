#include "SatelliteView.h"
#include <cassert>
#include <cstdio>
static void gsv(SatelliteView &v,const char *sentence,uint32_t now){
  char b[180];snprintf(b,sizeof(b),"%s",sentence);
  char *f[24]={};size_t n=1;f[0]=b;
  for(char*p=b;*p;p++)if(*p==','){*p=0;f[n++]=p+1;}
  v.gsv(f,n,now);
}
int main(){
  SatelliteView v;Sat out[SatelliteView::CAP];
  gsv(v,"$GPGSV,2,1,05,01,40,180,35,02,60,270,42,03,10,000,,04,20,100,25,1",100);
  gsv(v,"$GPGSV,2,2,05,05,70,045,45,1",120);
  gsv(v,"$GPGSV,1,1,01,01,40,180,44,5",150);
  gsv(v,"$GAGSV,1,1,01,01,20,090,30,7",200);
  assert(v.snapshot(out,300)==6);
  assert(out[0].system==GPS&&out[0].id==1&&out[0].cno==44);
  assert(out[2].cno==-1);assert(out[5].system==GAL);
  gsv(v,"$GPGSV,1,1,01,01,40,180,20,1",2000);
  assert(v.snapshot(out,2001)==6&&out[0].cno==20);
  uint8_t ubx[20]={};ubx[4]=1;ubx[5]=1;ubx[8]=2;ubx[9]=9;
  ubx[10]=48;ubx[11]=40;ubx[12]=14;ubx[13]=1;ubx[16]=8;
  assert(!v.navSat(ubx,19,2200));
  assert(v.navSat(ubx,20,2200));
  assert(v.snapshot(out,2300)==1&&out[0].system==GAL&&out[0].az==270&&out[0].used);
  assert(v.snapshot(out,13000)==0);
  v.reset();assert(v.snapshot(out,0)==0);
  FixTime f;f.sample(100,true,true);f.sample(300,true,true);f.sample(500,true,false);
  f.sample(700,false,false);f.sample(900,false,false);
  assert(f.receivedMs==600&&f.fixedMs==400&&f.rate()>66.6&&f.rate()<66.7);
  f.sample(10000,true,true);assert(f.receivedMs==600);
  FixTime wrap;wrap.sample(0xffffff00,true,true);wrap.sample(0x20,true,false);
  assert(wrap.fixedMs==288&&wrap.receivedMs==288);
  puts("GSV multi-message/multi-signal, NAV-SAT validation, expiry, FIX time/wrap: PASS");
}
