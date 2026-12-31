#pragma once
#include <Arduino.h>
#include <M5Unified.h>
#include <Wire.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "RollerNeedleMath.h"

#ifndef RTK_ENABLE_ROLLER
#define RTK_ENABLE_ROLLER 1
#endif
#ifndef RTK_ROLLER_DIAGNOSTIC_ONLY
#define RTK_ROLLER_DIAGNOSTIC_ONLY 1 // Keep AB automatic drive disabled until a jog has been verified.
#endif

// Only this worker uses the external I2C peripheral after begin().
// Port A GPIO53/54 are left to CatSerial; G49 / G50 are untouched.
// No 5V switching here: the modem uses the same rail.
namespace rollernav {
constexpr uint8_t ADDR=0x64;
constexpr int SDA_PIN=0,SCL_PIN=1;
constexpr uint32_t BUS_HZ=100000,PERIOD_MS=200,GUARD_MS=50;
constexpr int32_t MAX_CURRENT_RAW=10000; // 100 mA x100
constexpr int POLARITY=1; // Set -1 if needle mounting reverses rotation.
enum class State:uint8_t{Disabled,Starting,Absent,Idle,Tracking,Diagnostic,Fault,StopUnknown};
static std::atomic<State> state{State::Disabled};
inline State status(){return state.load();}
inline const char* shortLabel(){
  switch(status()){
    case State::Tracking:return "R:RUN";
    case State::Idle:return "R:OFF";
    case State::Starting:return "R:INI";
    case State::Diagnostic:return "R:CHK";
    case State::Fault:return "R:ERR";
    case State::StopUnknown:return "R:ERR";
    default:return "R:--";
  }
}
#if RTK_ENABLE_ROLLER
struct Command{bool valid;double errorM;uint32_t stamp;};
static QueueHandle_t queue=nullptr;
static TwoWire* wire=nullptr;
static uint8_t failedReg=0;
static int failedCode=0;

inline void publish(bool valid,double errorM,uint32_t stamp){
  if(!queue)return;
  Command c{valid&&std::isfinite(errorM),errorM,stamp};
  xQueueOverwrite(queue,&c); // Latest value only; never blocks GNSS/GUI.
}
static bool wr(uint8_t reg,const uint8_t* bytes,size_t n){
  wire->beginTransmission(ADDR);wire->write(reg);wire->write(bytes,n);
  int e=wire->endTransmission();
  if(e){failedReg=reg;failedCode=e;}
  return e==0;
}
static bool rd(uint8_t reg,uint8_t* bytes,size_t n){
  // Same repeated-START / STOP fallback as hardware-tested v3.
  for(int attempt=0;attempt<2;++attempt){
    wire->beginTransmission(ADDR);wire->write(reg);
    int e=wire->endTransmission(attempt!=0);
    if(!e){
      size_t got=wire->requestFrom(ADDR,n);
      if(got==n&&size_t(wire->available())>=n){
        for(size_t i=0;i<n;++i)bytes[i]=uint8_t(wire->read());
        return true;
      }
      while(wire->available())wire->read();
      e=100+int(got);
    }
    failedReg=reg;failedCode=e;vTaskDelay(pdMS_TO_TICKS(2));
  }
  return false;
}
static bool wr8(uint8_t reg,uint8_t value){return wr(reg,&value,1);}
static bool rd8(uint8_t reg,uint8_t& value){return rd(reg,&value,1);}
static bool wr32(uint8_t reg,int32_t value){
  uint32_t u=uint32_t(value);uint8_t b[4];
  for(int i=0;i<4;++i)b[i]=uint8_t(u>>(8*i));
  return wr(reg,b,4);
}
static bool rd32(uint8_t reg,int32_t& value){
  uint8_t b[4];if(!rd(reg,b,4))return false;
  uint32_t u=0;for(int i=0;i<4;++i)u|=uint32_t(b[i])<<(8*i);
  value=int32_t(u);return true;
}
static bool confirmedOff(){
  uint8_t out=1;
  return wr8(0x00,0)&&rd8(0x00,out)&&out==0;
}
// Faults are latched until reboot. If communication is lost while driving,
// keep attempting OFF; never automatically restart a faulted motor.
static void latchFault(const char* reason){
  const uint8_t reg=failedReg;const int code=failedCode;
  state.store(State::StopUnknown);
  const bool stopped=confirmedOff();
  Serial.printf("[ROLLER] FAULT: %s reg=0x%02X wire=%d\n",reason,reg,code);
  if(!stopped){
    Serial.println("[ROLLER] STOP not confirmed; disconnect motor power if unsafe");
    while(!confirmedOff())vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
  }
  state.store(State::Fault);
  Serial.println("[ROLLER] Motor OFF confirmed; reboot to retry");
  vTaskDelete(nullptr);
}
// One explicitly requested, unloaded +15 degree jog per boot.
// Automatic AB driving stays locked OFF; no motion until serial 'J'.
static void jogTest(){
  constexpr int32_t JOG_CURRENT_RAW=10000; // 100mA
  constexpr uint32_t JOG_MS=700;
  int32_t start=0,actual=0,speed=0,target=0,echo=0,limit=0,vin=0;
  uint8_t mode=0,out=1,err=0;
  if(!confirmedOff()){latchFault("jog initial OFF");return;}
  for(int i=0;i<5;++i){
    if(!rd32(0x34,vin)){latchFault("jog VIN read");return;}
    if(!roller_math::jogVoltageOK(vin)){
      Serial.printf("[ROLLER JOG] BLOCKED: VIN=%.2f V < 4.40 V; correct supply before retry\n",vin/100.0);
      return;
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  if(!wr8(0x01,2)||!wr32(0x20,JOG_CURRENT_RAW)||
     !wr8(0x0F,1)||!wr8(0x0A,1)){
    latchFault("jog setup");return;
  }
  vTaskDelay(pdMS_TO_TICKS(100));
  if(!rd8(0x01,mode)||mode!=2||!rd8(0x00,out)||out!=0||
     !rd8(0x0D,err)||err||!rd32(0x20,limit)||limit!=JOG_CURRENT_RAW||
     !rd32(0x90,start)||!roller_math::centerSafe(start)||
     !rd32(0x60,speed)||speed<-100||speed>100){
    latchFault("jog setup readback / shaft not stationary");return;
  }
  target=start+roller_math::JOG_DEG*roller_math::RAW_PER_DEG;
  if(!wr32(0x80,target)||!rd32(0x80,echo)||!roller_math::targetEchoOK(target,echo)){
    latchFault("jog target readback");return;
  }
  Serial.printf("[ROLLER JOG] startRaw=%ld targetRaw=%ld limit=100mA\n",long(start),long(target));
  if(!rd32(0x34,vin)){latchFault("jog VIN read");return;}
  if(!roller_math::jogVoltageOK(vin)){
    Serial.printf("[ROLLER JOG] BLOCKED: VIN=%.2f V < 4.40 V\n",vin/100.0);
    return;
  }
  const uint32_t started=millis();
  if(!wr8(0x00,1)||!rd8(0x00,out)||out!=1){latchFault("jog enable");return;}
  actual=start;
  while(millis()-started<JOG_MS){
    if(!rd32(0x34,vin)){latchFault("jog VIN read");return;}
    if(!roller_math::jogVoltageOK(vin)){latchFault("jog low VIN");return;}
    if(!rd32(0x90,actual)||!rd32(0x60,speed)||!roller_math::jogSafe(start,actual,speed)||
       !rd8(0x0D,err)||err||!rd8(0x01,mode)||mode!=2||!rd8(0x00,out)||out!=1){
      latchFault("jog range / speed / status");return;
    }
    // Stop as soon as the small commanded movement is reached.
    if(roller_math::targetEchoOK(target,actual))break;
    vTaskDelay(pdMS_TO_TICKS(20));
  }
  if(!confirmedOff()){latchFault("jog stop");return;}
  if(!rd32(0x90,actual)){latchFault("jog final position");return;}
  Serial.printf("[ROLLER JOG] OFF startRaw=%ld finalRaw=%ld deltaRaw=%ld deltaDeg=%+.2f\n",
    long(start),long(actual),long(int64_t(actual)-start),
    (double(actual)-double(start))/roller_math::RAW_PER_DEG);
  vTaskDelay(pdMS_TO_TICKS(250));
  if(!rd32(0x90,actual)||!rd8(0x00,out)||out!=0){latchFault("jog settled readback");return;}
  Serial.printf("[ROLLER JOG] SETTLED raw=%ld deltaDeg=%+.2f\n",long(actual),
    (double(actual)-double(start))/roller_math::RAW_PER_DEG);
}
// Passive diagnostics except for a single explicitly requested jog. 
static void diagnostic(int32_t center){
  state.store(State::Diagnostic);
  Serial.printf("[ROLLER] DIAG: AB drive LOCKED OFF, centerRaw=%ld; J = one unloaded +15 degree test (VIN >= 4.40 V)\n",long(center));
  bool jogUsed=false;
  for(;;){
    uint8_t mode=0,out=1,err=0,motorStatus=0;
    int32_t actual=0,target=0,speed=0,vin=0,current=0;
    if(!rd8(0x00,out)||out!=0){latchFault("diagnostic output not OFF");return;}
    if(!rd8(0x01,mode)||!rd8(0x0D,err)||!rd8(0x0C,motorStatus)||
       !rd32(0x90,actual)||!rd32(0x80,target)||!rd32(0x60,speed)||
       !rd32(0x34,vin)||!rd32(0xC0,current)){
      latchFault("diagnostic read error");return;
    }
    Serial.printf("[ROLLER DIAG] mode=%u out=%u status=%u E=%u raw=%ld targetRaw=%ld angle=%+.2f deg speed=%.2f rpm VIN=%.2f V I=%.2f mA\n",
      unsigned(mode),unsigned(out),unsigned(motorStatus),unsigned(err),long(actual),long(target),
      (double(actual)-double(center))/roller_math::RAW_PER_DEG,speed/100.0,vin/100.0,current/100.0);
    while(Serial.available()>0){
      const int c=Serial.read();
      if(c=='J'&&!jogUsed){
        jogUsed=true;
        jogTest();
        break;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}
static void task(void*){
  // Allow the 5V-powered Roller firmware to finish booting.
  vTaskDelay(pdMS_TO_TICKS(1200));
  if(!wire->begin(SDA_PIN,SCL_PIN,BUS_HZ)){
    state.store(State::Fault);Serial.println("[ROLLER] Wire begin failed");vTaskDelete(nullptr);return;
  }
  wire->setTimeOut(30);
  wire->beginTransmission(ADDR);
  if(wire->endTransmission()!=0){
    state.store(State::Absent);Serial.println("[ROLLER] 0x64 not found; navigation remains available");
    vTaskDelete(nullptr);return;
  }
  int32_t center=0,limit=0;uint8_t mode=0,out=1,err=0;
  if(!confirmedOff()){
    latchFault("initial output OFF");return;
  }
#if RTK_ROLLER_DIAGNOSTIC_ONLY
  // Preserve all existing motor configuration and inspect it with drive disabled.
  if(!rd32(0x90,center)){latchFault("diagnostic center read");return;}
  diagnostic(center);
  return;
#endif
  if(!wr8(0x01,2)||!wr32(0x20,MAX_CURRENT_RAW)||
     !wr8(0x0F,1)||!wr8(0x0A,1)){
    latchFault("initialization");return;
  }
  vTaskDelay(pdMS_TO_TICKS(100));
  if(!rd32(0x90,center)||!roller_math::centerSafe(center)||
     !rd32(0x20,limit)||limit!=MAX_CURRENT_RAW||
     !rd8(0x01,mode)||mode!=2||!rd8(0x00,out)||out!=0||
     !rd8(0x0D,err)||err){
    latchFault("init readback / center / motor error");return;
  }
  Serial.printf("[ROLLER] READY: centerRaw=%ld SDA=%d SCL=%d\n",long(center),SDA_PIN,SCL_PIN);
  state.store(State::Idle);
  Command c{false,0,0};
  bool enabled=false;
  int32_t lastTarget=center;
  TickType_t wake=xTaskGetTickCount();
  uint32_t lastCommandAt=0;
  for(;;){
    // Actual-angle safety monitor at nominal 20Hz; command updates remain 5Hz.
    const TickType_t period=pdMS_TO_TICKS(GUARD_MS);
    if(TickType_t(xTaskGetTickCount()-wake)>=period)wake=xTaskGetTickCount();
    vTaskDelayUntil(&wake,period);
    Command next;
    if(xQueueReceive(queue,&next,0)==pdPASS)c=next;
    int32_t raw=0;
    bool valid=c.valid&&roller_math::fresh(millis(),c.stamp)&&
               roller_math::target(center,c.errorM,POLARITY,raw);
    if(!valid){
      if(enabled){
        if(!confirmedOff()){latchFault("GNSS stale / stop");return;}
        enabled=false;state.store(State::Idle);
        Serial.println("[ROLLER] OFF: no fresh guidance");
      }
      continue;
    }
    if(!rd8(0x0D,err)||err||!rd8(0x01,mode)||mode!=2||
       !rd8(0x00,out)||out!=(enabled?1:0)){
      latchFault("motor status / reset / I2C");return;
    }
    int32_t actual=0,speed=0;
    if(!rd32(0x90,actual)||!rd32(0x60,speed)||
       !roller_math::actualInRange(center,actual)||!roller_math::speedSafe(speed)){
      Serial.printf("[ROLLER] guard center=%ld actual=%ld speedRaw=%ld\n",long(center),long(actual),long(speed));
      latchFault("actual angle / speed guard");return;
    }
    if(!roller_math::fresh(millis(),c.stamp)){
      if(enabled){
        if(!confirmedOff()){latchFault("guidance expired during I2C");return;}
        enabled=false;state.store(State::Idle);
      }
      continue;
    }
    // Set the target before enabling torque; never enable before fresh AB result.
    if(!enabled||(raw!=lastTarget&&millis()-lastCommandAt>=PERIOD_MS)){
      int32_t echo=0;
      if(!wr32(0x80,raw)||!rd32(0x80,echo)||!roller_math::targetEchoOK(raw,echo)){
        Serial.printf("[ROLLER] target=%ld readback=%ld\n",long(raw),long(echo));
        latchFault("position target readback");return;
      }
      lastTarget=raw;lastCommandAt=millis();
    }
    if(!enabled){
      // Recheck the age after the I2C reads before applying torque.
      if(!roller_math::fresh(millis(),c.stamp))continue;
      if(!wr8(0x00,1)||!rd8(0x00,out)||out!=1){
        latchFault("enable readback");return;
      }
      enabled=true;state.store(State::Tracking);
      Serial.println("[ROLLER] Tracking AB line");
    }
  }
}
// Call in setup before CatSerial.begin(). M5 internal I2C remains untouched.
// Release the default external I2C mapping (G53/54), as in tested v3.
inline bool begin(){
  if(queue)return true;
  int ext=int(M5.Ex_I2C.getPort()),in=int(M5.In_I2C.getPort());
  if((ext!=0&&ext!=1)||ext==in){
    state.store(State::Fault);Serial.println("[ROLLER] unexpected I2C port mapping");return false;
  }
  if(M5.Ex_I2C.isEnabled())M5.Ex_I2C.release();
  wire=ext==0?&Wire:&Wire1;
  queue=xQueueCreate(1,sizeof(Command));
  if(!queue){state.store(State::Fault);return false;}
  state.store(State::Starting);
  if(xTaskCreate(task,"roller_i2c",4096,nullptr,1,nullptr)!=pdPASS){
    vQueueDelete(queue);queue=nullptr;state.store(State::Fault);return false;
  }
  return true;
}
#else
inline bool begin(){return true;}
inline void publish(bool,double,uint32_t){}
#endif
}
