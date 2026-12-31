#include <cassert>
#include <cstdio>
#include <cmath>
#include "Lightbar.h"
using namespace lightbar;
static int lit(const Frame& f){int n=0;for(auto c:f.p)n+=bool(c.r||c.g||c.b);return n;}
int main(){
 assert(lit(render(false,true,0,true,32))==0);
 assert(lit(render(true,true,NAN,true,32))==0);
 auto f=render(true,true,.02,true,32);assert(lit(f)==1&&f.p[7].r==32&&f.p[7].b==32);
 f=render(true,true,.05,true,32);assert(lit(f)==3&&f.p[8].g==32&&f.p[9].g==32);
 f=render(true,true,-.09,true,32);assert(lit(f)==5&&f.p[3].r==16&&f.p[3].g==16);
 f=render(true,true,.2,true,100);assert(lit(f)==8&&f.p[14].r==48);
 f=render(true,false,.2,false,32,true);assert(lit(f)==8&&f.p[0].r==8&&f.p[7].r==8&&f.p[7].b==0);
 assert(same(f,f)&&!same(f,Frame{}));
 // Original hexcolorarw3 indexing, direction/work indicators and limit.
 for(int i=-6;i<=6;i++){
  f=renderHex(true,i*.02,true,32,false);
  int idx=HexPath[i+6],a=std::abs(i);
  assert(f.p[36].g==5&&f.p[6].b==5);
  assert(lit(f)==(i==0?3:4));
  if(a==0)assert(f.p[idx].b==32&&f.p[idx].r==0&&f.p[idx].g==0);
  else if(a<=2)assert(f.p[idx].g==32&&f.p[idx].r==0);
  else if(a<=4)assert(f.p[idx].g==32&&f.p[idx].r==32);
  else assert(f.p[idx].r==32&&f.p[idx].g==0);
 }
 f=renderHex(true,-.019,true,32,true);assert(f.p[18].b==32&&f.p[33].g==5);
 f=renderHex(true,.2,false,32,true);assert(f.p[21].r==8&&f.p[33].g==2&&f.p[6].b==0&&f.p[18].r==2);
 f=renderHex(true,.2,true,32,true,true);assert(f.p[15].r==32&&f.p[36].g==5);
 f=renderHex(false,.2,true,32,true);assert(lit(f)==1&&f.p[6].b==5);
 f=renderHex(true,NAN,false,32,false);assert(lit(f)==0);
 f=renderHex(true,.12,true,255,false);assert(f.p[21].r==48);
 puts("Lightbar: thresholds, direction, invalid, float, dimming and brightness PASS");
}
