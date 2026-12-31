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
 puts("Lightbar: thresholds, direction, invalid, float, dimming and brightness PASS");
}
