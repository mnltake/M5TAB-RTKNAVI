#pragma once
#include <Arduino.h>
#include <esp32-hal-rmt.h>
#include "Lightbar.h"
namespace lightbar {
static int pin=-1;
static bool ready=false,hasFrame=false,transmitPending=false,hexMode=false;
static Frame previous;
static rmt_data_t symbols[MaxCount*24+1]{};
static bool writeFrame(const Frame& f){
 if(!ready)return false;
 if(transmitPending&&!rmtTransmitCompleted(pin))return false;
 transmitPending=false;
 if(hasFrame&&same(f,previous))return true;
 unsigned k=0;
 for(int i=0;i<(hexMode?HexCount:Count);i++){
  auto c=f.p[i];
  const uint8_t grb[]={c.g,c.r,c.b};
  for(auto component:grb)for(int n=7;n>=0;n--){
   bool high=(component>>n)&1;
   symbols[k].level0=1;
   // SK6812 (HEX): 0.3/0.9 us for 0, 0.6/0.6 us for 1.
   // WS2812 (STRIP): retain the existing 0.4/0.8, 0.8/0.4 timing.
   symbols[k].duration0=hexMode?(high?6:3):(high?8:4);
   symbols[k].level1=0;
   symbols[k].duration1=hexMode?(high?6:9):(high?4:8);
   ++k;
  }
 }
 // WS2812-compatible reset/latch: 300 us at 10 MHz, held low.
 symbols[k].level0=0;symbols[k].duration0=1500;
 symbols[k].level1=0;symbols[k].duration1=1500;
 if(!rmtWrite(pin,symbols,k+1,20)){Serial.println("[LEDBAR] RMT write failed");hasFrame=false;transmitPending=true;return false;}
 previous=f;hasFrame=true;return true;
}
static bool begin(int p,bool hex=false){
 hexMode=hex;hasFrame=false;transmitPending=false;pin=p;ready=rmtInit(pin,RMT_TX_MODE,RMT_MEM_NUM_BLOCKS_1,10000000);
 if(ready){rmtSetEOT(pin,0);writeFrame(Frame{});}
 return ready;
}
}
