#pragma once
#include <cmath>
#include <cstdint>
namespace lightbar {
constexpr int Count=15,Center=7,MaxBrightness=48;
struct RGB {uint8_t r=0,g=0,b=0;};
struct Frame {RGB p[Count]{};};
inline Frame render(bool valid,bool fixed,double errorM,bool working,int brightness,bool reverse=false){
 Frame f;
 if(!valid||!std::isfinite(errorM))return f;
 int b=brightness<0?0:brightness>MaxBrightness?MaxBrightness:brightness;
 if(!working)b=(b+3)/4;
 uint8_t v=uint8_t(b);
 f.p[Center]=fixed?RGB{v,v,v}:RGB{v,uint8_t(v/2),0};
 double cm=std::abs(errorM*100.0);
 if(cm<=2)return f;
 // 2..6 cm: green 1-2; 6..10 cm: yellow 3-4;
 // 10..15 cm: red 5-7. Saturate outside the gauge range.
 int n=cm<=4?1:cm<=6?2:cm<=8?3:cm<=10?4:cm<=12?5:cm<=14?6:7;
 int dir=(errorM>0?1:-1)*(reverse?-1:1);
 for(int i=1;i<=n;i++){
  RGB c=i<=2?RGB{0,v,0}:i<=4?RGB{uint8_t(v/2),uint8_t(v/2),0}:RGB{v,0,0};
  f.p[Center+i*dir]=c;
 }
 return f;
}
inline bool same(const Frame& a,const Frame& b){
 for(int i=0;i<Count;i++)if(a.p[i].r!=b.p[i].r||a.p[i].g!=b.p[i].g||a.p[i].b!=b.p[i].b)return false;
 return true;
}
}
