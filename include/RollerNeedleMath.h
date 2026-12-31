#pragma once
#include <cmath>
#include <cstdint>

// Pure math shared with PC tests. Positive travel-relative error -> positive
// motor angle. Roller I2C position register = degrees * 10000.
namespace roller_math {
constexpr double FULL_SCALE_M=0.15; // +/-15 cm -> +/-90 degrees (270..0..90)
constexpr int32_t SWEEP_RAW=900000; // 90 degrees
constexpr int64_t LIMIT_RAW=2100000000LL;
constexpr uint32_t COMMAND_MAX_AGE_MS=700;
inline bool fresh(uint32_t now,uint32_t stamp){
  return uint32_t(now-stamp)<COMMAND_MAX_AGE_MS;
}
inline bool target(int32_t center,double errorM,int direction,int32_t& raw){
  if(!std::isfinite(errorM)||(direction!=1&&direction!=-1))return false;
  double e=errorM>FULL_SCALE_M?FULL_SCALE_M:errorM< -FULL_SCALE_M?-FULL_SCALE_M:errorM;
  int64_t v=int64_t(center)+direction*int64_t(std::lround(e/FULL_SCALE_M*SWEEP_RAW));
  if(v< -LIMIT_RAW||v>LIMIT_RAW)return false;
  raw=int32_t(v);return true;
}
// Limits are a supervisory guard, not a mechanical hard stop.
inline bool actualInRange(int32_t center,int32_t actual){
  int64_t delta=int64_t(actual)-center;
  return delta>=-950000&&delta<=950000; // +/-95 degrees incl. small overshoot
}
inline bool speedSafe(int32_t speedRaw){
  return speedRaw>=-6000&&speedRaw<=6000; // +/-60 rpm
}
inline bool targetEchoOK(int32_t requested,int32_t echo){
  int64_t delta=int64_t(requested)-echo;
  return delta>=-100&&delta<=100; // Allow firmware rounding by 0.01 deg
}
inline bool centerSafe(int32_t center){
  return int64_t(center)-SWEEP_RAW>=-LIMIT_RAW&&int64_t(center)+SWEEP_RAW<=LIMIT_RAW;
}
}
