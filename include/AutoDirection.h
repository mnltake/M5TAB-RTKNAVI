#pragma once
#include <cmath>
#include <cstdint>
#include "ABGeometry.h"
#include "UbxHpEpoch.h"
// Direction of travel, not vehicle yaw when driving in reverse.
namespace abdir {
constexpr double MIN_SPEED_KMH=1.0, MAX_HEAD_ACC_DEG=30.0, ALIGN_DEG=45.0;
constexpr unsigned REQUIRED_EPOCHS=3;
constexpr uint32_t MAX_EPOCH_GAP_MS=1000;
struct Tracker {
  int confirmed=0; // +1 A->B, -1 B->A, 0 unknown
  int pending=0;
  unsigned count=0;
  bool manual=false,seen=false;
  uint32_t lastTow=0;
  void reset(){*this=Tracker{};}
  void clearPending(){pending=0;count=0;}
  void flip(abnav::Line& line){
    line.reverse=!line.reverse;
    manual=!confirmed||line.reverse!=(confirmed<0);
    clearPending();
  }
  const char* mode()const{return manual?"MAN":confirmed?"AUTO":"WAIT";}
  // Returns true when the displayed direction or mode changes.
  bool update(abnav::Line& line,bool valid,uint32_t tow,double speed,double course,double headAcc){
    if(!line.hasB||!valid){clearPending();seen=false;return false;}
    if(seen&&tow==lastTow)return false; // redraws are not new GNSS observations
    if(seen){
      uint32_t dt=(tow+hpepoch::WEEK_MS-lastTow)%hpepoch::WEEK_MS;
      if(dt>hpepoch::WEEK_MS/2)return false; // out-of-order epoch
      if(dt>MAX_EPOCH_GAP_MS)clearPending();
    }
    lastTow=tow;seen=true;
    if(!std::isfinite(speed)||speed<MIN_SPEED_KMH||
       !std::isfinite(course)||!std::isfinite(headAcc)||headAcc<=0||headAcc>MAX_HEAD_ACC_DEG){
      clearPending();return false;
    }
    const double angle=std::abs(std::remainder(course-line.bearing(),360.0));
    int observed=angle<=ALIGN_DEG?1:angle>=180.0-ALIGN_DEG?-1:0;
    if(!observed||observed==confirmed){clearPending();return false;}
    if(observed!=pending){pending=observed;count=1;}else ++count;
    if(count<REQUIRED_EPOCHS)return false;
    confirmed=observed;clearPending();manual=false;
    line.reverse=confirmed<0; // never change width, AB points, offset or locked lane
    return true;
  }
};
}
