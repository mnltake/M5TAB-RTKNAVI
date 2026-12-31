#pragma once
#include <Arduino.h>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#ifndef RTK_ENABLE_MODEM
#define RTK_ENABLE_MODEM 1
#endif
#if RTK_ENABLE_MODEM
#define TINY_GSM_MODEM_SIM7080
#define TINY_GSM_RX_BUFFER 2048
#include <TinyGsmClient.h>
#endif
#include "RuntimeConfig.h"
#include "RtcmParser.h"

// Modem owns UART and TCP connection exclusively in its own FreeRTOS task.
#if RTK_ENABLE_MODEM
static HardwareSerial CatSerial(1);
static TinyGsm modem(CatSerial);
static TinyGsmClient caster(modem,0);
#endif
static QueueHandle_t rtcmQueue=nullptr;
static std::atomic<bool> usbAcceptRtcm{false};
static std::atomic<uint32_t> netBytes{0}, rtcmFrames{0}, rtcmBadCrc{0}, rtcmDropped{0}, rtcmSentBytes{0}, rtcmSentFrames{0}, txErrors{0}, lastSentAt{0};
static std::atomic<uint32_t> lastRtcmType{0};
static std::atomic<int> csq{-1};
enum NetState : int { NET_INIT,NET_MODEM_ERROR,NET_REGISTER,NET_NO_NETWORK,NET_PDP,NET_PDP_ERROR,NET_CONFIG,NET_CONNECT,NET_TCP_ERROR,NET_AUTH_ERROR,NET_CASTER_ERROR,NET_STREAM,NET_RETRY,NET_DISABLED };
static std::atomic<int> netState{NET_INIT};
static const char* netStateName(int s){
  switch(s){
    case NET_INIT:return "MODEM INIT";case NET_MODEM_ERROR:return "MODEM NO RESPONSE";
    case NET_REGISTER:return "LTE REGISTERING";case NET_NO_NETWORK:return "NO LTE NETWORK";
    case NET_PDP:return "PDP ACTIVATING";case NET_PDP_ERROR:return "PDP FAILED";
    case NET_CONFIG:return "CHECK SD config.ini / NTRIP";case NET_CONNECT:return "NTRIP CONNECTING";
    case NET_TCP_ERROR:return "TCP CONNECT FAILED";case NET_AUTH_ERROR:return "NTRIP AUTH FAILED";
    case NET_CASTER_ERROR:return "NTRIP RESPONSE ERROR";case NET_STREAM:return "NTRIP STREAMING";
    case NET_RETRY:return "RECONNECTING";case NET_DISABLED:return "USB DIAGNOSTIC (LTE OFF)";default:return "UNKNOWN";
  }
}
static void updateNet(NetState s){
  netState.store(s);Serial.printf("[LTE] %s\n",netStateName(s));
}
#include "WorkHistoryQueue.h"
#include "RainQueue.h"
#if RTK_ENABLE_MODEM
#include "WorkHistoryTls.h"
#include "RainTls.h"
static void handleRtcmFrame(const uint8_t*p,uint16_t n){
  rtcmFrames.fetch_add(1);
  lastRtcmType.store((uint16_t(p[3])<<4)|(p[4]>>4));
  if(!rtcmQueue||!usbAcceptRtcm.load()){rtcmDropped.fetch_add(1);return;}
  RtcmPacket packet{};packet.arrived=millis();packet.length=n;
  memcpy(packet.bytes,p,n);
  if(xQueueSend(rtcmQueue,&packet,0)!=pdTRUE)rtcmDropped.fetch_add(1);
}
static void handleBadCrc(){rtcmBadCrc.fetch_add(1);}
static RtcmParser rtcmParser(handleRtcmFrame,handleBadCrc);

static String b64(const String &input){
  static const char a[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  String out;out.reserve(((input.length()+2)/3)*4);
  for(size_t i=0;i<input.length();i+=3){
    uint32_t c=uint32_t(uint8_t(input[i]))<<16;
    if(i+1<input.length())c|=uint32_t(uint8_t(input[i+1]))<<8;
    if(i+2<input.length())c|=uint8_t(input[i+2]);
    out+=a[(c>>18)&63];out+=a[(c>>12)&63];
    out+=i+1<input.length()?a[(c>>6)&63]:'=';
    out+=i+2<input.length()?a[c&63]:'=';
  }
  return out;
}
static bool readCasterLine(String &line,uint32_t deadline){
  line="";
  while(int32_t(deadline-millis())>0){
    if(caster.available()>0){
      int ch=caster.read();
      if(ch<0)continue;
      if(ch=='\n')return true;
      if(ch=='\r')continue;
      if(line.length()>=512)return false;
      line+=char(ch);
    }else{
      if(!caster.connected())return false;
      vTaskDelay(pdMS_TO_TICKS(10));
    }
  }
  return false;
}
static bool startNtrip(){
  String request="GET /";
  request+=rtkcfg::data.NTRIP_MOUNT;
  request+=" HTTP/1.0\r\nHost: ";request+=rtkcfg::data.NTRIP_HOST;request+=":";request+=String(rtkcfg::data.NTRIP_PORT);
  request+="\r\nUser-Agent: NTRIP Tab5RTK/0.3\r\nAccept: */*\r\nConnection: close\r\n";
  if(rtkcfg::data.NTRIP_REQUIRE_AUTH||rtkcfg::data.NTRIP_USER[0]){
    String userpass=String(rtkcfg::data.NTRIP_USER)+":"+rtkcfg::data.NTRIP_PASSWORD;
    request+="Authorization: Basic ";request+=b64(userpass);request+="\r\n";
  }
  request+="\r\n";
  if(caster.write((const uint8_t*)request.c_str(),request.length())!=request.length()){
    updateNet(NET_CASTER_ERROR);return false;
  }
  // Never print the request or credentials.
  String line;uint32_t deadline=millis()+20000;
  if(!readCasterLine(line,deadline)){updateNet(NET_CASTER_ERROR);return false;}
  // Do not dump arbitrary server headers (they may contain sensitive details).
  if(line=="ICY 200 OK"){return true;} // NTRIP v1: data may follow the first CRLF directly.
  if(line.startsWith("HTTP/") && (line.indexOf(" 401")>=0||line.indexOf(" 403")>=0)){
    updateNet(NET_AUTH_ERROR);return false;
  }
  if(!line.startsWith("HTTP/")||line.indexOf(" 200")<0){
    updateNet(NET_CASTER_ERROR);return false;
  }
  size_t headerBytes=0;
  for(;;){
    if(!readCasterLine(line,deadline)){updateNet(NET_CASTER_ERROR);return false;}
    if(!line.length())return true;
    headerBytes+=line.length();
    if(headerBytes>8192){updateNet(NET_CASTER_ERROR);return false;}
    line.toLowerCase();
    // We request NTRIP Rev.1 / HTTP 1.0. Reject an encoded response.
    if(line.startsWith("transfer-encoding:")&&line.indexOf("chunked")>=0){
      Serial.println("[LTE] Chunked response not supported in v0.3");
      updateNet(NET_CASTER_ERROR);return false;
    }
    if(line.startsWith("content-type:")&&line.indexOf("sourcetable")>=0){
      updateNet(NET_CASTER_ERROR);return false;
    }
  }
}
// All calls run on LTE task, including calls during HTTPS I/O.
static uint32_t streamLastData=0,streamLastValid=0,streamPrevFrames=0;
static void pumpRtcm(){
  uint8_t b[512];
  int available=caster.available();
  if(available<=0)return;
  int n=caster.read(b,available>int(sizeof(b))?int(sizeof(b)):available);
  if(n<=0)return;
  netBytes.fetch_add(uint32_t(n));streamLastData=millis();
  for(int i=0;i<n;++i)rtcmParser.feed(b[i]);
  uint32_t frames=rtcmFrames.load();
  if(frames!=streamPrevFrames){streamLastValid=millis();streamPrevFrames=frames;}
}
static void ntripTask(void*){
  CatSerial.setRxBufferSize(4096);
  CatSerial.begin(rtkcfg::data.CATM_BAUD,SERIAL_8N1,rtkcfg::data.CATM_RX_PIN,rtkcfg::data.CATM_TX_PIN);
  vTaskDelay(pdMS_TO_TICKS(1200));
  bool modemReady=false;
  for(;;){
    if(!modemReady){
      updateNet(NET_INIT);
      if(!modem.init()){updateNet(NET_MODEM_ERROR);vTaskDelay(pdMS_TO_TICKS(5000));continue;}
      // Use the documented AT commands directly; compatible with TinyGSM 0.12.0.
      modem.sendAT("+CNMP=38");
      if(modem.waitResponse(5000L)!=1)Serial.println("[LTE] CNMP command not accepted");
      modem.sendAT("+CMNB=1");
      if(modem.waitResponse(5000L)!=1)Serial.println("[LTE] CMNB command not accepted");
      // Configure initial PDP context before network registration as well.
      // TinyGSM activates the rtkcfg::data.APN via gprsConnect() after registration.
      modem.sendAT("+CGDCONT=1,\"IP\",\"",rtkcfg::data.APN,"\"");
      if(modem.waitResponse(5000L)!=1)Serial.println("[LTE] CGDCONT not accepted; trying TinyGSM PDP activation");
      modemReady=true;
    }
    updateNet(NET_REGISTER);
    if(!modem.waitForNetwork(90000L)){
      csq.store(modem.getSignalQuality());updateNet(NET_NO_NETWORK);
      modemReady=false;vTaskDelay(pdMS_TO_TICKS(10000));continue;
    }
    csq.store(modem.getSignalQuality());
    updateNet(NET_PDP);
    if(!modem.isGprsConnected()&&!modem.gprsConnect(rtkcfg::data.APN,"","")){
      updateNet(NET_PDP_ERROR);modemReady=false;vTaskDelay(pdMS_TO_TICKS(10000));continue;
    }
    if(!rtkcfg::ntripReady()){
      updateNet(NET_CONFIG); // Edit SD config.ini and restart.
      for(;;)vTaskDelay(pdMS_TO_TICKS(1000));
    }
    updateNet(NET_CONNECT);
    caster.stop();
    if(!caster.connect(rtkcfg::data.NTRIP_HOST,rtkcfg::data.NTRIP_PORT)){
      updateNet(NET_TCP_ERROR);vTaskDelay(pdMS_TO_TICKS(10000));continue;
    }
    if(!startNtrip()){
      caster.stop();vTaskDelay(pdMS_TO_TICKS(15000));continue;
    }
    rtcmParser.reset();updateNet(NET_STREAM);
    streamLastData=streamLastValid=millis();streamPrevFrames=rtcmFrames.load();
    uint32_t lastSignal=millis(),lastConnCheck=millis();
    for(;;){
      pumpRtcm();
      worklog::Job job;
      if(worklog::jobs&&xQueueReceive(worklog::jobs,&job,0)==pdTRUE){
        // SHP jobs are not retried. END jobs retry from the UI task
        // using the same timestamp and point identity.
        worklog::done(job.token,worklog::post(job,pumpRtcm)?worklog::Status::Sent:worklog::Status::Failed,job.ended);
        pumpRtcm();
      }
      rain::Job rainJob;
      if(rain::jobs&&xQueueReceive(rain::jobs,&rainJob,0)==pdTRUE){rain::done(rain::fetch(rainJob,pumpRtcm));pumpRtcm();}
      vTaskDelay(pdMS_TO_TICKS(10));
      if(millis()-lastConnCheck>=1000){lastConnCheck=millis();if(!caster.connected())break;}
      if(millis()-lastSignal>=30000){csq.store(modem.getSignalQuality());lastSignal=millis();}
      if(millis()-streamLastData>20000||millis()-streamLastValid>30000)break;
    }
    updateNet(NET_RETRY);
    worklog::Job abandoned;
    while(worklog::jobs&&xQueueReceive(worklog::jobs,&abandoned,0)==pdTRUE)
      worklog::done(abandoned.token,worklog::Status::Offline,abandoned.ended);
    rain::Job abandonedRain;
    if(rain::jobs&&xQueueReceive(rain::jobs,&abandonedRain,0)==pdTRUE){rain::Reply r{};r.token=abandonedRain.token;r.status=rain::Status::Offline;rain::done(r);}
    caster.stop();
    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

#endif // RTK_ENABLE_MODEM

