// Ver.0.8.18-dev pioarduino: Tab5 + EVK-X20P native USB CDC + Cat.M LTE/NTRIP.
// ESP-IDF 5.5.2; retain the previously verified (5.4.x) FS workaround, re-test on hardware.
// Explicit GNSS CONFIG actions only; no automatic configuration writes. RTCM3 forwarded.
// Unplug EVK-X20P before boot; plug in after "Connect EVK-X20P".
#include <Arduino.h>
#include <M5Unified.h>
#include <sdkconfig.h>
#include <usb/usb_host.h>
#include <esp_err.h>
#include <esp_intr_alloc.h>
#include <esp_system.h>
#include <soc/usb_dwc_struct.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <cmath>
#include <stdlib.h>
#include <string.h>
#include "NtripLink.h"
#include "SatelliteView.h"
#include "UbxHpEpoch.h"
#include "BleKeypad.h"
#include "JstClock.h"
#include "MemoryDiagnostic.h"
#include "GnssConfig.h"

// SHP map creation, pass geometry and display rendering share the Arduino loop.
// Reserve enough stack up front; this overrides Arduino-ESP32's default 8 KiB.
SET_LOOP_TASK_STACK_SIZE(24 * 1024);

static gnsscfg::Controller gnssConfig;
static bool txConfig=false;
static constexpr uint8_t CDC_CTRL_IF=0, CDC_DATA_IF=1, EP_IN=0x82, EP_OUT=0x01;
static uint8_t epIn=EP_IN,epOut=EP_OUT, dataIf=CDC_DATA_IF;
static bool ftdiMode=false,ftdiReady=false;
static unsigned ftdiStep=0,ftdiBaudIndex=0,ftdiBaud=38400;
static bool transportReady(){return !ftdiMode||ftdiReady;}
static void failOpen(const char*,esp_err_t);
static constexpr size_t RX_SIZE=64;
static usb_host_client_handle_t client=nullptr;
static usb_device_handle_t gnss=nullptr;
static usb_transfer_t *rx=nullptr,*ctrl=nullptr,*tx=nullptr;
static bool ready=false, claim0=false, claim1=false;
static bool rxBusy=false, ctrlBusy=false, txBusy=false, stopping=false, flushed=false;
static uint16_t txInFlightLen=0;
static RtcmPacket usbPacket;
static bool connected=false;
static uint8_t pending[32]; static size_t pendingCount=0;
static uint32_t bytesRx=0, nmeaCount=0, ubxCount=0, badChecks=0, lastRx=0;
static char linkText[96]="Starting USB host";
static char latestNmea[170]="";
static char latestUbx[64]="";
static bool haveBytes=false;

struct Fix {
  bool received=false, valid=false;
  int quality=0, sats=0;
  double lat=NAN, lon=NAN, h=NAN, hdop=NAN, acc=NAN, vacc=NAN, speed=NAN;
  uint32_t stamp=0;
};
static Fix gga, pvt;
static hpepoch::Epoch hpEpoch;
static SatelliteView satelliteView;
static FixTime fixTime;
static double rmcSpeed=NAN;
static uint32_t rmcStamp=0;
static bool rmcSeen=false;

static void setLink(const char *msg) {
  snprintf(linkText,sizeof(linkText),"%s",msg);
  Serial.println(linkText);
}
static void forceFullSpeed() {
  if (!USB_DWC_HS.hcfg_reg.fslssupp) USB_DWC_HS.hcfg_reg.fslssupp=1;
}
static void daemonTask(void *) {
  for (;;) {
    forceFullSpeed();
    uint32_t flags=0;
    esp_err_t e=usb_host_lib_handle_events(pdMS_TO_TICKS(10),&flags);
    if(e!=ESP_OK && e!=ESP_ERR_TIMEOUT) vTaskDelay(pdMS_TO_TICKS(10));
  }
}
static int hexDigit(char c) {
  if(c>='0' && c<='9') return c-'0';
  if(c>='A' && c<='F') return c-'A'+10;
  if(c>='a' && c<='f') return c-'a'+10;
  return -1;
}
static double number(const char *s) {
  if(!s || !*s) return NAN;
  char *end=nullptr; double d=strtod(s,&end);
  return (end!=s && *end==0 && std::isfinite(d))?d:NAN;
}
static double nmeaCoord(const char *s,const char *hem,bool isLat) {
  double v=number(s);
  if(!std::isfinite(v)||v<0||!hem||strlen(hem)!=1) return NAN;
  if(isLat ? (hem[0]!='N' && hem[0]!='S') : (hem[0]!='E' && hem[0]!='W')) return NAN;
  double deg=floor(v/100.0), mins=v-deg*100;
  if(mins>=60) return NAN;
  double dec=deg+mins/60;
  if(dec>(isLat?90:180)) return NAN;
  return hem[0]=='S'||hem[0]=='W' ? -dec:dec;
}
static void parseNmea(char *s) {
  if(!gnssConfig.navAllowed())return;
  char *star=strchr(s,'*');
  if(!star||strlen(star)!=3) {++badChecks;return;}
  int hi=hexDigit(star[1]),lo=hexDigit(star[2]);
  uint8_t chk=0;
  for(char *p=s+1;p<star;++p) chk^=uint8_t(*p);
  if(hi<0||lo<0||chk!=uint8_t((hi<<4)|lo)){++badChecks;return;}
  ++nmeaCount;
  snprintf(latestNmea,sizeof(latestNmea),"%s",s);
  if(rtkcfg::data.LOG_NMEA)Serial.println(s);
  *star=0;
  char *f[24]={}; size_t n=1; f[0]=s;
  for(char *p=s;*p && n<24;++p) if(*p==','){*p=0;f[n++]=p+1;}
  size_t len=strlen(f[0]);
  if(len<4)return;
  const char *type=f[0]+len-3;
  if(strcmp(type,"GGA")==0 && n>9){
    Fix v; v.received=true;v.stamp=millis();
    v.quality=atoi(f[6]);v.sats=atoi(f[7]);
    v.lat=nmeaCoord(f[2],f[3],true);v.lon=nmeaCoord(f[4],f[5],false);
    v.hdop=number(f[8]);v.h=number(f[9]);
    v.valid=v.quality>0&&std::isfinite(v.lat)&&std::isfinite(v.lon);
    gga=v;
  } else if(strcmp(type,"GSV")==0){
    satelliteView.gsv(f,n,millis());
  } else if(strcmp(type,"RMC")==0 && n>7){
    rmcSpeed=strcmp(f[2],"A")==0?number(f[7])*1.852:NAN;
    rmcStamp=millis();rmcSeen=true;
  }
}
static uint32_t u32(const uint8_t*p){
  return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
}
static int32_t i32(const uint8_t *p){return static_cast<int32_t>(u32(p));}
static void parseUbx(uint8_t cls,uint8_t id,const uint8_t *p,uint16_t len){
  if(len<=3072){
    auto oldModel=gnssConfig.model;bool wasVerified=gnssConfig.verified;gnssConfig.onMessage(cls,id,p,len);
    if(!wasVerified&&gnssConfig.verified)hpEpoch.reset(); // require post-readback fix for permanent SAVE
    if(oldModel!=gnssConfig.model){
      Serial.printf("[GNSS] %s FW=%s\n",gnsscfg::modelName(gnssConfig.model),gnssConfig.firmware);
      if(ftdiMode&&gnssConfig.model==gnsscfg::Model::F9P){char msg[96];snprintf(msg,sizeof(msg),"FTDI F9P UART%d %u baud",gnssConfig.port,ftdiBaud);setLink(msg);}
      if(connected&&gnssConfig.navAllowed())usbAcceptRtcm.store(true);
    }
  }
  if(!gnssConfig.navAllowed())return;
  ++ubxCount; snprintf(latestUbx,sizeof(latestUbx),"UBX %02X-%02X len=%u",cls,id,len);
  if(cls==0x01&&id==0x14){hpEpoch.onHp(p,len,millis());return;}
  if(cls==0x01&&id==0x07){
    hpEpoch.onPvt(p,len,millis());
    // NAV-PVT validDate + validTime + fullyResolved; UTC for TLS and press timestamp.
    uint32_t now=millis();
    if(len==92&&(p[11]&7)==7&&jstclock::due(now)){
      int64_t sec=worklog::utcSeconds(int(p[4])|(int(p[5])<<8),p[6],p[7],p[8],p[9],p[10]);
      int64_t utc=0;int32_t us=0;
      if(jstclock::splitUtc(sec,i32(p+16),utc,us)){
        timeval tv{};tv.tv_sec=utc;tv.tv_usec=us;
        if(settimeofday(&tv,nullptr)==0){
          if(!jstclock::synced)Serial.println("[CLOCK] GNSS UTC synchronized; JST display ready");
          jstclock::markSync(now);
        }
      }
    }
  }
  if(cls==0x01&&id==0x35){if(len<=3072)satelliteView.navSat(p,len,millis());return;}
  if(cls!=0x01||id!=0x07||len<92)return;
  Fix v; v.received=true;v.stamp=millis();
  uint8_t fix=p[20], flags=p[21], carr=(flags>>6)&3;
  v.valid=(flags&1)!=0 && (fix==1 || fix==2 || fix==3 || fix==4);
  v.sats=p[23]; v.lat=i32(p+28)*1e-7; v.lon=i32(p+24)*1e-7;
  v.h=i32(p+36)*0.001; v.acc=u32(p+40)*0.001; v.vacc=u32(p+44)*0.001; v.speed=i32(p+60)*0.0036;
  if(v.valid) v.quality=(fix==1?6:(carr==2?4:carr==1?5:(flags&2)?2:1));
  pvt=v;
}
static char nmea[170];static size_t nmeaLen=0;static bool inNmea=false;
static uint8_t state=0,uc=0,ui=0,ca=0,cb=0;static uint16_t ul=0,up=0;static uint8_t payload[3072];
static void addChecksum(uint8_t b){ca+=b;cb+=ca;}
static void feedByte(uint8_t b){
  if(state){
    switch(state){
      case 1:state=b==0x62?2:b==0xB5?1:0;ca=cb=0;break;
      case 2:uc=b;addChecksum(b);state=3;break;
      case 3:ui=b;addChecksum(b);state=4;break;
      case 4:ul=b;addChecksum(b);state=5;break;
      case 5:ul|=uint16_t(b)<<8;addChecksum(b);up=0;state=ul>8192?0:ul?6:7;break;
      case 6:if(up<sizeof(payload))payload[up]=b; ++up;addChecksum(b);if(up==ul)state=7;break;
      case 7:if(b==ca)state=8;else{++badChecks;state=0;}break;
      case 8:if(b==cb)parseUbx(uc,ui,payload,ul);else ++badChecks;state=0;break;
    }
    return;
  }
  if(b==0xB5){inNmea=false;nmeaLen=0;state=1;return;}
  if(b=='$'){inNmea=true;nmeaLen=0;nmea[nmeaLen++]=char(b);return;}
  if(!inNmea)return;
  if(b=='\r')return;
  if(b=='\n'){nmea[nmeaLen]=0;parseNmea(nmea);inNmea=false;return;}
  if(b<32||b>126||nmeaLen>=sizeof(nmea)-1){inNmea=false;return;}
  nmea[nmeaLen++]=char(b);
}
static void resetData(){
  gga=Fix{};pvt=Fix{};hpEpoch.reset();satelliteView.reset();fixTime=FixTime{};rmcSeen=false;haveBytes=false;
  nmeaCount=ubxCount=badChecks=bytesRx=0;
  state=0;inNmea=false;nmeaLen=0;latestNmea[0]=latestUbx[0]=0;
}
static void rxDone(usb_transfer_t*t){
  rxBusy=false;
  if(t->status==USB_TRANSFER_STATUS_COMPLETED && !stopping){
    if(t->actual_num_bytes>0&&transportReady()){
      unsigned n=0;
      if(ftdiMode)n=ftdi::payload(t->data_buffer,t->actual_num_bytes,RX_SIZE,[](uint8_t b){feedByte(b);});
      else{n=t->actual_num_bytes;for(unsigned i=0;i<n;i++)feedByte(t->data_buffer[i]);}
      if(n){bytesRx+=n;lastRx=millis();haveBytes=true;}
    }
  }else if(!stopping){
    Serial.printf("Bulk IN stopped: status=%d\n",int(t->status));
    stopping=true;connected=false;usbAcceptRtcm.store(false);setLink("USB RX stopped; reconnect EVK");
  }
}
static void txDone(usb_transfer_t*t){
  txBusy=false;
  if(t->status==USB_TRANSFER_STATUS_COMPLETED && t->actual_num_bytes==txInFlightLen){
    if(!txConfig){rtcmSentFrames.fetch_add(1);rtcmSentBytes.fetch_add(txInFlightLen);lastSentAt.store(millis());}
  }else{
    if(txConfig)gnssConfig.fail("CONFIG USB OUT FAILED");else txErrors.fetch_add(1);
    Serial.printf("GNSS USB OUT failed: status=%d bytes=%d/%u\n",int(t->status),t->actual_num_bytes,txInFlightLen);
    if(!stopping){stopping=true;connected=false;usbAcceptRtcm.store(false);setLink("RTCM USB OUT stopped; reconnect EVK");}
  }
}
static void ctrlDone(usb_transfer_t*t){
  ctrlBusy=false;
  if(ftdiMode){
    if(stopping)return;
    if(t->status!=USB_TRANSFER_STATUS_COMPLETED){Serial.printf("[FTDI] ctrl step=%u status=%d\n",ftdiStep,int(t->status));failOpen("FTDI control failed",ESP_FAIL);return;}
    ++ftdiStep;return;
  }
  Serial.printf("CDC DTR/RTS result=%d\n",int(t->status));
  // A STALL on modem control is nonfatal; native u-blox USB may ignore it.
}
static void onClientEvent(const usb_host_client_event_msg_t*e,void*){
  if(e->event==USB_HOST_CLIENT_EVENT_NEW_DEV && pendingCount<sizeof(pending))
    pending[pendingCount++]=e->new_dev.address;
  else if(e->event==USB_HOST_CLIENT_EVENT_DEV_GONE && e->dev_gone.dev_hdl==gnss){
    stopping=true;connected=false;usbAcceptRtcm.store(false);setLink("EVK disconnected");
  }
}
static void failOpen(const char *where,esp_err_t e){
  Serial.printf("%s: %s\n",where,esp_err_to_name(e));setLink("USB GNSS setup failed; reconnect");
  stopping=true;connected=false;usbAcceptRtcm.store(false);
}
static void inspectDevice(uint8_t addr){
  usb_device_handle_t dev=nullptr;
  if(usb_host_device_open(client,addr,&dev)!=ESP_OK)return;
  const usb_device_desc_t *d=nullptr;
  if(usb_host_get_device_descriptor(dev,&d)!=ESP_OK||!d){usb_host_device_close(client,dev);return;}
  Serial.printf("USB ADDR=%u VID=%04X PID=%04X CLASS=%02X\n",addr,d->idVendor,d->idProduct,d->bDeviceClass);
  if(!gnsscfg::supported(d->idVendor,d->idProduct)||gnss){
    usb_host_device_close(client,dev);return;
  }
  ftdiMode=ftdi::supported(d->idVendor,d->idProduct);ftdiReady=false;ftdiStep=0;ftdiBaudIndex=0;
  epIn=EP_IN;epOut=EP_OUT;dataIf=CDC_DATA_IF;
  if(ftdiMode){
    const usb_config_desc_t* conf=nullptr;ftdi::Endpoints endpoints{};
    if(usb_host_get_active_config_descriptor(dev,&conf)!=ESP_OK||!conf){usb_host_device_close(client,dev);setLink("FTDI config descriptor unavailable");return;}
    const auto* raw=reinterpret_cast<const uint8_t*>(conf);size_t n=uint16_t(raw[2])|(uint16_t(raw[3])<<8);
    if(n>4096||!ftdi::endpoints(raw,n,endpoints)){usb_host_device_close(client,dev);setLink("FTDI bulk endpoints not found");return;}
    epIn=endpoints.in;epOut=endpoints.out;dataIf=endpoints.iface;
    ftdiBaud=rtkcfg::data.GNSS_FTDI_BAUD?rtkcfg::data.GNSS_FTDI_BAUD:ftdi::baudRates[0];
    Serial.printf("[FTDI] if=%u IN=%02X OUT=%02X baud=%u UART%d\n",dataIf,epIn,epOut,ftdiBaud,rtkcfg::data.GNSS_FTDI_UART);
  }
  gnss=dev;stopping=false;flushed=false;
  esp_err_t e=ESP_OK;
  if(!ftdiMode){e=usb_host_interface_claim(client,gnss,CDC_CTRL_IF,0);if(e!=ESP_OK){failOpen("Claim CDC control",e);return;}claim0=true;}
  e=usb_host_interface_claim(client,gnss,dataIf,0);
  if(e!=ESP_OK){failOpen("Claim GNSS data",e);return;}claim1=true;
  e=usb_host_transfer_alloc(RX_SIZE,0,&rx);
  if(e!=ESP_OK){failOpen("Allocate RX",e);return;}
  rx->device_handle=gnss;rx->bEndpointAddress=epIn;rx->callback=rxDone;rx->num_bytes=RX_SIZE;
  e=usb_host_transfer_alloc(sizeof(usbPacket.bytes),0,&tx);
  if(e!=ESP_OK){failOpen("Allocate RTCM OUT",e);return;}
  tx->device_handle=gnss;tx->bEndpointAddress=epOut;tx->callback=txDone;
  resetData();lastSentAt.store(0);if(rtcmQueue)xQueueReset(rtcmQueue);connected=true;
  gnssConfig.connect(d->idProduct,ftdiMode?rtkcfg::data.GNSS_FTDI_UART:0);usbAcceptRtcm.store(!ftdiMode&&gnssConfig.navAllowed());
  char msg[96];snprintf(msg,sizeof(msg),"%s connected (%04X:%04X)",ftdiMode?"FTDI UART":"Native USB CDC",d->idVendor,d->idProduct);setLink(msg);
  if(ftdiMode){
    if(usb_host_transfer_alloc(8,0,&ctrl)!=ESP_OK){failOpen("FTDI control alloc",ESP_ERR_NO_MEM);return;}
    ctrl->device_handle=gnss;ctrl->bEndpointAddress=0;ctrl->num_bytes=8;ctrl->callback=ctrlDone;return;
  }
  // USB CDC SET_CONTROL_LINE_STATE (DTR + RTS = 3), no payload.
  if(usb_host_transfer_alloc(8,0,&ctrl)==ESP_OK){
    const uint8_t setup[8]={0x21,0x22,0x03,0x00,CDC_CTRL_IF,0x00,0x00,0x00};
    memcpy(ctrl->data_buffer,setup,sizeof(setup));
    ctrl->device_handle=gnss;ctrl->bEndpointAddress=0;ctrl->num_bytes=8;ctrl->callback=ctrlDone;
    e=usb_host_transfer_submit_control(client,ctrl);ctrlBusy=(e==ESP_OK);
    if(e!=ESP_OK)Serial.printf("DTR/RTS not submitted: %s\n",esp_err_to_name(e));
  }
}
static void serviceUSB(){
  if(stopping&&gnss){
    if(!flushed){
      usbAcceptRtcm.store(false);gnssConfig.disconnect();
      if(rtcmQueue)xQueueReset(rtcmQueue);
      if(claim1){
        usb_host_endpoint_halt(gnss,epIn);usb_host_endpoint_flush(gnss,epIn);
        usb_host_endpoint_halt(gnss,epOut);usb_host_endpoint_flush(gnss,epOut);
      }
      flushed=true;
    }
    if(rxBusy||ctrlBusy||txBusy)return;
    if(rx){usb_host_transfer_free(rx);rx=nullptr;}
    if(ctrl){usb_host_transfer_free(ctrl);ctrl=nullptr;}
    if(tx){usb_host_transfer_free(tx);tx=nullptr;}
    if(claim1){if(usb_host_interface_release(client,gnss,dataIf)!=ESP_OK)return;claim1=false;}
    if(claim0){if(usb_host_interface_release(client,gnss,CDC_CTRL_IF)!=ESP_OK)return;claim0=false;}
    if(usb_host_device_close(client,gnss)!=ESP_OK)return;
    gnss=nullptr;stopping=false;connected=false;ftdiMode=ftdiReady=false;
  }
  if(connected&&ftdiMode&&!ftdiReady&&!ctrlBusy&&!txBusy){
    if(ftdiStep>=ftdi::ControlCount){
      ftdiReady=true;resetData();gnssConfig.connect(0x6015,rtkcfg::data.GNSS_FTDI_UART);
      Serial.printf("[FTDI] %u baud 8N1 ready, probing MON-VER\n",ftdiBaud);
    }else{
      auto c=ftdi::control(ftdiStep,ftdiBaud);
      uint8_t setup[]={0x40,c.request,uint8_t(c.value),uint8_t(c.value>>8),uint8_t(c.index),uint8_t(c.index>>8),0,0};
      memcpy(ctrl->data_buffer,setup,8);ctrl->num_bytes=8;
      esp_err_t e=usb_host_transfer_submit_control(client,ctrl);
      if(e==ESP_OK)ctrlBusy=true;else failOpen("FTDI control submit",e);
    }
  }
  if(connected&&transportReady()){
    bool probe=gnssConfig.waiting==gnsscfg::Step::Probe;gnssConfig.timeout(millis());
    if(ftdiMode&&probe&&!gnssConfig.busy()&&gnssConfig.model==gnsscfg::Model::Unknown&&!rtkcfg::data.GNSS_FTDI_BAUD&&ftdiBaudIndex+1<ftdi::BaudCount){
      ftdiBaud=ftdi::baudRates[++ftdiBaudIndex];ftdiReady=false;ftdiStep=0;
      gnssConfig.connect(0x6015,rtkcfg::data.GNSS_FTDI_UART);Serial.printf("[FTDI] probe timeout, try %u baud\n",ftdiBaud);
    }
  }
  if(connected&&transportReady()&&tx&&!txBusy&&!ctrlBusy&&gnssConfig.queued!=gnsscfg::Step::None){
    auto f=gnssConfig.next();
    if(f.n&&f.n<=sizeof(usbPacket.bytes)){
      memcpy(tx->data_buffer,f.bytes,f.n);tx->num_bytes=f.n;txInFlightLen=f.n;txConfig=true;
      esp_err_t e=usb_host_transfer_submit(tx);
      if(e==ESP_OK){txBusy=true;gnssConfig.sent(millis());}
      else {gnssConfig.fail("CFG TX submit failed");failOpen("CFG OUT submit",e);}
    }else gnssConfig.fail("CFG frame invalid");
  }
  if(connected&&transportReady()&&tx&&!txBusy&&rtcmQueue&&gnssConfig.navAllowed()){
    if(xQueueReceive(rtcmQueue,&usbPacket,0)==pdTRUE){
      if(millis()-usbPacket.arrived>3000){rtcmDropped.fetch_add(1);}
      else if(usbPacket.length<=sizeof(usbPacket.bytes)){
        memcpy(tx->data_buffer,usbPacket.bytes,usbPacket.length);
        tx->num_bytes=usbPacket.length;txInFlightLen=usbPacket.length;txConfig=false;
        esp_err_t e=usb_host_transfer_submit(tx);
        if(e==ESP_OK)txBusy=true;
        else{txErrors.fetch_add(1);failOpen("RTCM OUT submit",e);}
      }
    }
  }
  if(connected&&transportReady()&&rx&&!rxBusy){
    esp_err_t e=usb_host_transfer_submit(rx);
    if(e==ESP_OK)rxBusy=true;else failOpen("Bulk IN submit",e);
  }
}
static const char* fixName(int q){
  switch(q){case 4:return "RTK FIX";case 5:return "RTK FLOAT";case 2:return "DGPS";case 1:return "SINGLE";case 6:return "DR";default:return "NO FIX";}
}
#if RTK_MEMORY_DIAG
static memdiag::Monitor memoryMonitor;
static void serviceMemory(uint32_t now){
  memoryMonitor.sample(now);
  if(!memoryMonitor.logDue(now))return;
  const auto& i=memoryMonitor.internal;const auto& p=memoryMonitor.psram;
  Serial.printf("[MEM] INTERNAL bytes: used=%lu free=%lu min=%lu largest=%lu | PSRAM bytes: used=%lu free=%lu min=%lu largest=%lu\n",
    (unsigned long)i.allocated,(unsigned long)i.free,(unsigned long)i.minimum,(unsigned long)i.largest,
    (unsigned long)p.allocated,(unsigned long)p.free,(unsigned long)p.minimum,(unsigned long)p.largest);
  Serial.printf("[STACK] loopTask min-free=%lu bytes\n",(unsigned long)uxTaskGetStackHighWaterMark(nullptr));
}
#endif
static char shown[RTK_MEMORY_DIAG?14:12][170]={};
static void line(int i,const char*s,uint16_t color=TFT_WHITE){
  if(strcmp(shown[i],s)==0)return;
  snprintf(shown[i],sizeof(shown[i]),"%s",s);
  constexpr int pitch=RTK_MEMORY_DIAG?42:52;
  int y=80+i*pitch;
  M5.Display.fillRect(10,y,M5.Display.width()-20,pitch-8,TFT_BLACK);
  M5.Display.setTextSize(2);
  M5.Display.setCursor(14,y+8);M5.Display.setTextColor(color,TFT_BLACK);M5.Display.print(s);
}
static void drawDiagnostic(){
  char b[170];uint32_t now=millis();
  line(0,linkText,connected?TFT_GREEN:TFT_WHITE);
  bool fresh=connected&&haveBytes&&now-lastRx<3000;
  snprintf(b,sizeof(b),"RX %lu bytes  NMEA %lu  UBX %lu  checksum errors %lu", (unsigned long)bytesRx,(unsigned long)nmeaCount,(unsigned long)ubxCount,(unsigned long)badChecks);line(1,b);
  bool pu=fresh&&pvt.received&&now-pvt.stamp<3000;
  bool ga=fresh&&gga.received&&now-gga.stamp<3000;
  Fix v=pu?pvt:gga;
  bool current=pu||ga;
  snprintf(b,sizeof(b),"Position: %s   Source: %s",current?fixName(v.valid?v.quality:0):"WAIT / STALE",pu?"UBX NAV-PVT":ga?"NMEA GGA":"--");
  line(2,b,current&&v.quality==4&&v.valid?TFT_GREEN:current&&v.quality==5?TFT_YELLOW:TFT_WHITE);
  if(current&&v.valid)snprintf(b,sizeof(b),"Lat %.8f    Lon %.8f",v.lat,v.lon);else strcpy(b,"Lat --    Lon --");line(3,b);
  if(current&&v.valid)snprintf(b,sizeof(b),"Altitude (MSL) %.3f m   Satellites %d",v.h,v.sats);else snprintf(b,sizeof(b),"Altitude --   Satellites %d",current?v.sats:0);line(4,b);
  if(pu&&v.valid)snprintf(b,sizeof(b),"Horizontal accuracy %.3f m",v.acc);
  else if(ga&&std::isfinite(v.hdop))snprintf(b,sizeof(b),"HDOP %.2f",v.hdop);else strcpy(b,"Accuracy --");line(5,b);
  double sp=pu&&v.valid?v.speed:fresh&&rmcSeen&&now-rmcStamp<3000?rmcSpeed:NAN;
  if(std::isfinite(sp))snprintf(b,sizeof(b),"Speed %.2f km/h",sp);else strcpy(b,"Speed --");line(6,b);
  snprintf(b,sizeof(b),"Last NMEA: %.125s",latestNmea[0]?latestNmea:"--");line(7,b);
  snprintf(b,sizeof(b),"Last UBX: %s",latestUbx[0]?latestUbx:"--");line(8,b);
  int signal=csq.load(),state=netState.load();
  if(signal>=0&&signal<=31)snprintf(b,sizeof(b),"LTE-M / NTRIP: %s   RSSI %d dBm",netStateName(state),-113+2*signal);
  else snprintf(b,sizeof(b),"LTE-M / NTRIP: %s   RSSI --",netStateName(state));
  line(9,b,state==NET_STREAM?TFT_GREEN:TFT_YELLOW);
  snprintf(b,sizeof(b),"RTCM: %lu valid  type %u   USB OUT %lu frames / %lu bytes",
      (unsigned long)rtcmFrames.load(),(unsigned)lastRtcmType.load(),(unsigned long)rtcmSentFrames.load(),(unsigned long)rtcmSentBytes.load());
  line(10,b);
  uint32_t lastOut=lastSentAt.load(),age=millis()-lastOut;
  if(connected&&lastOut&&age<60000)snprintf(b,sizeof(b),"Last USB OUT %.1f s   CRC errors %lu   dropped %lu   TX errors %lu",
      age/1000.0,(unsigned long)rtcmBadCrc.load(),(unsigned long)rtcmDropped.load(),(unsigned long)txErrors.load());
  else snprintf(b,sizeof(b),"Last USB OUT --   CRC errors %lu   dropped %lu   TX errors %lu",
      (unsigned long)rtcmBadCrc.load(),(unsigned long)rtcmDropped.load(),(unsigned long)txErrors.load());
  line(11,b);
#if RTK_MEMORY_DIAG
  memoryMonitor.sample(now);
  memdiag::format(b,sizeof(b),"INT HEAP",memoryMonitor.internal);line(12,b,TFT_WHITE);
  memdiag::format(b,sizeof(b),"PSRAM HEAP",memoryMonitor.psram);line(13,b,TFT_WHITE);
#endif
}
#include "SdFields.h"
#include "Dashboard.h"
#define RTK_GNSS_CONFIG 1
static bool configOverlayDraw();
#include "Guidance.h"
#include "GnssConfigPopup.h"
static bool configOverlayDraw(){if(!gnsspopup::show)return false;gnsspopup::draw();return true;}
#include "LightbarRmt.h"
#include "WebDisplay.h"
void setup(){
  auto cfg=M5.config();M5.begin(cfg);Serial.begin(115200);
  // Keep the previous landscape selection, rotated 180 degrees (not mirrored).
  M5.Display.setRotation(3);if(M5.Display.width()<M5.Display.height())M5.Display.setRotation(2);M5.Display.fillScreen(TFT_BLACK);M5.Display.setTextSize(2);M5.Display.setTextColor(TFT_WHITE,TFT_BLACK);
  M5.Display.setCursor(12,20);M5.Display.printf("X20P / F9P RTK LTE-M MONITOR  v0.8.18-dev  /  IDF %s",esp_get_idf_version());
  M5.Display.setBrightness(theme::day.brightness);
  M5.Power.setExtOutput(true);
  Serial.printf("ESP-IDF %s / Arduino project v0.8.18-dev\n",esp_get_idf_version());
  Serial.printf("[STACK] loopTask configured=%lu bytes min-free=%lu bytes\n",(unsigned long)getArduinoLoopTaskStackSize(),(unsigned long)uxTaskGetStackHighWaterMark(nullptr));
#if defined(CONFIG_USB_HOST_HUBS_SUPPORTED) && CONFIG_USB_HOST_HUBS_SUPPORTED
  Serial.println("SDK: USB hub support ENABLED");
#else
  Serial.println("WARNING: USB hub support NOT ENABLED in SDK; EVK-X20P needs it.");
#endif
  // Load the one SD settings file before any worker can access it.
  M5.Display.setCursor(12,65);M5.Display.print("Reading SD /config.ini ...");
  auto cr=sdfields::loadConfig();
  Serial.printf("[CONFIG] %s",rtkcfg::statusName(cr.status));
  if(cr.line)Serial.printf(" line %u",cr.line);
  if(cr.reason[0])Serial.printf(" (%s)",cr.reason);
  Serial.println();
  Serial.printf("[CONFIG] NTRIP=%s InfluxDB=%s Yahoo=%s\n",
    rtkcfg::ntripReady()?"READY":"NOT CONFIGURED",
    rtkcfg::historyReady()?"READY":"NOT CONFIGURED",
    rtkcfg::rainReady()?"READY":"NOT CONFIGURED");
  M5.Display.setCursor(12,100);M5.Display.print(rtkcfg::statusName(cr.status));
  heightpopup::maxVAccCm=rtkcfg::data.HEIGHT_MAX_VACC_CM;
  bool gpioSwitch=rtkcfg::loaded()&&rtkcfg::data.WORK_SWITCH_GPIO;
  coverpopup::configureSwitch(gpioSwitch,rtkcfg::data.WORK_SWITCH_DEBOUNCE_MS);
  if(gpioSwitch){pinMode(rtkcfg::data.WORK_SWITCH_PIN,INPUT_PULLUP);Serial.printf("[WORKSW] Ext.Port1 GPIO%d active %s (DOWN = %s)\n",rtkcfg::data.WORK_SWITCH_PIN,rtkcfg::data.WORK_SWITCH_ACTIVE_LOW?"LOW":"HIGH",rtkcfg::data.WORK_SWITCH_ACTIVE_LOW?"CLOSED":"OPEN");}
  else Serial.println("[WORKSW] MANUAL");
  if(rtkcfg::loaded()&&rtkcfg::data.LED_BAR_ENABLE){
    bool ok=lightbar::begin(rtkcfg::data.LED_BAR_PIN,rtkcfg::data.LED_BAR_HEX);
    Serial.printf("[LEDBAR] %s GPIO%d %s\n",rtkcfg::data.LED_BAR_HEX?"HEX":"STRIP",rtkcfg::data.LED_BAR_PIN,ok?"READY":"INIT FAILED");
  }
#if RTK_WEB_DISPLAY
  if(rtkcfg::data.WEB_AP_ENABLE){
    if(!rtkcfg::webReady())Serial.println("[WEB] Disabled: set WEB_AP_PASSWORD (8-63 ASCII chars)");
    else if(!webdisplay::begin())Serial.println("[WEB] Start failed; RTK continues");
  }
#endif
  usb_host_config_t hc={};hc.skip_phy_setup=false;hc.intr_flags=ESP_INTR_FLAG_LEVEL1;
  esp_err_t e=usb_host_install(&hc);
  if(e!=ESP_OK){setLink(esp_err_to_name(e));blekey::begin();draw();return;}
  forceFullSpeed();
  if(xTaskCreate(daemonTask,"usb_daemon",4096,nullptr,5,nullptr)!=pdPASS){setLink("USB daemon failed");blekey::begin();draw();return;}
  usb_host_client_config_t cc={};cc.is_synchronous=false;cc.max_num_event_msg=16;
  cc.async.client_event_callback=onClientEvent;cc.async.callback_arg=nullptr;
  e=usb_host_client_register(&cc,&client);
  if(e!=ESP_OK){setLink(esp_err_to_name(e));blekey::begin();draw();return;}
  ready=true;setLink("Connect X20P / F9P USB");
  if(!blekey::begin())Serial.println("[BLE] Keypad worker start failed");
  if(!rain::begin())Serial.println("[RAIN] Queue allocation failed");
  if(!worklog::begin())Serial.println("[WORK] Queue allocation failed");
  if(!sdfields::begin(worklog::submit))Serial.println("[SHP] Worker start failed");
#if RTK_ENABLE_MODEM
  if(!rtkcfg::ntripReady()){updateNet(NET_CONFIG);}
  else {
  rtcmQueue=xQueueCreate(12,sizeof(RtcmPacket));
  if(!rtcmQueue){Serial.println("[LTE] RTCM queue allocation failed");updateNet(NET_MODEM_ERROR);}
  else if(xTaskCreate(ntripTask,"lte_ntrip",24576,nullptr,2,nullptr)!=pdPASS){
    Serial.println("[LTE] NTRIP task allocation failed");updateNet(NET_MODEM_ERROR);
  }
  }
#else
  updateNet(NET_DISABLED);
#endif
  draw();
}
void loop(){
  M5.update();
  if(ready){
    usb_host_client_handle_events(client,pdMS_TO_TICKS(10));
    serviceUSB();
    for(size_t i=0;i<pendingCount;i++)inspectDevice(pending[i]);
    pendingCount=0;serviceUSB();
  }else delay(50);
  if(gnsspopup::show)gnsspopup::touch();
  else if(!guidanceMode&&!coverpopup::show&&M5.Touch.getCount()){
    auto t=M5.Touch.getDetail();
    if(t.wasPressed()&&t.x>=430&&t.x<535&&t.y>=8&&t.y<50)gnsspopup::open();
    else screenTouch();
  }else screenTouch();
  // Only the main loop operates UI/GNSS state. At most one fresh physical key per cycle.
  blekey::Event event;
  if(blekey::poll(event)){
    Serial.printf("[KEY] %s\n",blekey::label(event.key));
    if(gnsspopup::show){if(event.key==blekey::Key::Enter)gnsspopup::close();}
    else physicalKey(event.key);
  }
  if(coverpopup::gpioMode){
    bool changed=coverpopup::serviceSwitch(worksw::isDown(digitalRead(rtkcfg::data.WORK_SWITCH_PIN)==HIGH,rtkcfg::data.WORK_SWITCH_ACTIVE_LOW),millis(),gnav::selected);
    if(changed){gnav::controlsDirty=true;Serial.printf("[WORKSW] %s armed=%d recording=%d\n",coverpopup::workInput.active?"ON":"OFF",int(coverpopup::armed),int(coverpopup::grid.recording));}
  }
  static uint32_t next=0;
  if(millis()-next>=200){
    next=millis();draw();
#if RTK_WEB_DISPLAY
    webdisplay::publish(millis());
#endif
#if RTK_MEMORY_DIAG
    // Collect even with a map active; opening Diagnostics is not required.
    serviceMemory(millis());
#endif
    if(lightbar::ready){
      auto v=gnav::live(millis());auto r=v.usable?gnav::lineAB.solve(v.pos):abnav::Result{};
      bool working=coverpopup::gpioMode?coverpopup::workInput.active:coverpopup::grid.recording;
      auto f=rtkcfg::data.LED_BAR_HEX?
        lightbar::renderHex(r.valid,r.errorTravel,working,rtkcfg::data.LED_BAR_BRIGHTNESS,
          gnav::lineAB.reverse,rtkcfg::data.LED_BAR_REVERSE):
        lightbar::render(r.valid,v.fix,r.errorTravel,working,rtkcfg::data.LED_BAR_BRIGHTNESS,rtkcfg::data.LED_BAR_REVERSE);
      lightbar::writeFrame(f);
    }
  }
}


