#include <cassert>
#include <cstdio>
#include "LightbarRmt.h"
static unsigned byteAt(int pos,bool hex){
 unsigned v=0;
 for(int i=0;i<8;i++){
  auto d=captured[pos*8+i];
  assert(d.level0==1&&d.level1==0&&d.duration0+d.duration1==12);
  unsigned hi=d.duration0;
  assert(hex?(hi==3||hi==6):(hi==4||hi==8));
  v=(v<<1)|(hi==(hex?6:8));
 }
 return v;
}
int main(){
 using namespace lightbar;
 assert(begin(49,true));
 assert(captured.size()==37*24+1);
 for(int i=0;i<37*3;i++)assert(byteAt(i,true)==0);
 auto f=renderHex(true,.12,true,32,false);
 assert(writeFrame(f)&&captured.size()==37*24+1);
 for(int i=0;i<37;i++){
  assert(byteAt(i*3,true)==f.p[i].g);
  assert(byteAt(i*3+1,true)==f.p[i].r);
  assert(byteAt(i*3+2,true)==f.p[i].b);
 }
 assert(captured.back().duration0==1500&&captured.back().duration1==1500&&captured.back().level0==0&&captured.back().level1==0);
 assert(begin(49,false)&&captured.size()==15*24+1);
 f=render(true,true,.1,true,32);
 assert(writeFrame(f)&&captured.size()==15*24+1);
 for(int i=0;i<15;i++){
  assert(byteAt(i*3,false)==f.p[i].g);
  assert(byteAt(i*3+1,false)==f.p[i].r);
  assert(byteAt(i*3+2,false)==f.p[i].b);
 }
 puts("Mock RMT: HEX 37/STRIP 15, GRB data, pulse timing and reset PASS");
}
