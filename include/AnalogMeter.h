// Gauge geometry is independent of M5GFX so it can be tested on a PC.
// Included by Guidance.h; rendering uses M5GFX's normal drawing primitives.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdint.h>
namespace abmeter {
constexpr double FULL_SCALE_CM=50.0;
constexpr double SWEEP_DEG=135.0;
constexpr double METER_DEG_TO_RAD=0.01745329251994329577;
struct Point {int x,y;};
// Meter area on the Tab5 1280x720 landscape display.
struct Layout {int x,y,w,h;double scale;};
inline Layout layout(bool full){
  return full?Layout{290,10,700,700,1.67}:Layout{350,101,580,418,1.0};
}
inline bool meterTap(int x,int y){
  return x>=338&&x<942&&y>=65&&y<530;
}
struct Reading {
  bool valid=false,over=false,center=false;
  double cm=0,angle=0;
};
inline Reading reading(bool valid,double errorM){
  Reading r;
  if(!valid||!std::isfinite(errorM))return r;
  r.valid=true;r.cm=errorM*100.0;
  if(!std::isfinite(r.cm)){r.valid=false;return r;}
  r.over=std::abs(r.cm)>FULL_SCALE_CM;
  r.center=std::abs(r.cm)<=2.0;
  double v=r.cm>FULL_SCALE_CM?FULL_SCALE_CM:r.cm< -FULL_SCALE_CM?-FULL_SCALE_CM:r.cm;
  r.angle=v/FULL_SCALE_CM*SWEEP_DEG;
  return r;
}
inline Point polar(int cx,int cy,double radius,double degrees){
  double a=degrees*METER_DEG_TO_RAD;
  return {cx+int(std::lround(std::sin(a)*radius)),cy-int(std::lround(std::cos(a)*radius))};
}
inline void number(char*buf,size_t size,const Reading&r){
  if(!r.valid){std::snprintf(buf,size,"-- cm");return;}
  // Whole centimeters (round nearest), including beyond dial range.
  double v=std::round(r.cm);
  if(v==0)std::snprintf(buf,size,"0 cm");
  else std::snprintf(buf,size,"%+.0f cm",v);
}
}
