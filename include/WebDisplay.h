#pragma once
// Included after Guidance.h. UI/GNSS loop owns source maps and publishes copies.
// HTTP task never accesses the live map arrays, touches SD, or issues commands.
#ifndef RTK_WEB_DISPLAY
#define RTK_WEB_DISPLAY 1
#endif
#if RTK_WEB_DISPLAY
// Explicit dependency for PlatformIO LDF (framework library, not registry).
#include <Network.h>
#include <WiFi.h>
#include <esp_http_server.h>
#include <esp_heap_caps.h>
#include <driver/gpio.h>
#include <new>
#include <freertos/semphr.h>
#include "WebDisplayData.h"
#include "WebDisplayPage.h"
namespace webdisplay {
struct Shared {
 char json[4096]{};
 // Escaped field names live in PSRAM with the snapshot, not on loopTask.
 char field[768]{},heightField[768]{};
 Raster work{},height{};
 uint32_t stamp=0;
 bool published=false;
};
static Shared* snap=nullptr;
static uint8_t* response=nullptr; // exclusively HTTP task; largest map payload
static SemaphoreHandle_t lock=nullptr;
static httpd_handle_t server=nullptr;
static bool ready=false,haveMaps=false;
static uint32_t lastMaps=0;
static heightmap::Stats hstats{};
static esp_err_t unavailable(httpd_req_t* req){
 httpd_resp_set_status(req,"503 Service Unavailable");
 httpd_resp_set_hdr(req,"Cache-Control","no-store");
 return httpd_resp_sendstr(req,"WAIT");
}
static esp_err_t root(httpd_req_t* req){
 httpd_resp_set_type(req,"text/html; charset=utf-8");
 httpd_resp_set_hdr(req,"Cache-Control","no-store");
 return httpd_resp_send(req,page,sizeof(page)-1);
}
static esp_err_t data(httpd_req_t* req){
 if(!lock||xSemaphoreTake(lock,pdMS_TO_TICKS(30))!=pdTRUE)return unavailable(req);
 size_t len=0;const char* type="application/octet-stream";
 if(snap->published&&millis()-snap->stamp<=2500){
  if(!strcmp(req->uri,"/api/state")){
   type="application/json; charset=utf-8";len=strlen(snap->json);memcpy(response,snap->json,len);
  }else{
   const auto& src=!strcmp(req->uri,"/api/work")?snap->work:snap->height;
   len=src.length();memcpy(response,src.bytes,len);
  }
 }
 xSemaphoreGive(lock);
 if(!len)return unavailable(req);
 httpd_resp_set_hdr(req,"Cache-Control","no-store");
 httpd_resp_set_type(req,type);
 // Mutex released before networking, so a slow tablet cannot stall GNSS.
 return httpd_resp_send(req,reinterpret_cast<const char*>(response),len);
}
static void cleanup(){
 if(server){httpd_stop(server);server=nullptr;}
 if(lock){vSemaphoreDelete(lock);lock=nullptr;}
 if(snap){free(snap);snap=nullptr;}if(response){free(response);response=nullptr;}
 ready=false;
}
static bool begin(){
 if(!rtkcfg::webReady())return false;
 // Allocate only when enabled, and fail without affecting RTK if memory is low.
 void* memory=heap_caps_calloc(1,sizeof(Shared),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
 if(memory)snap=new(memory) Shared{};
 response=static_cast<uint8_t*>(heap_caps_malloc(sizeof(Raster),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
 lock=xSemaphoreCreateMutex();
 if(!snap||!response||!lock){cleanup();return false;}
 // Official Tab5 ESP32-C6 hosted SDIO pinout. Init before the BLE worker.
 WiFi.setPins(GPIO_NUM_12,GPIO_NUM_13,GPIO_NUM_11,GPIO_NUM_10,GPIO_NUM_9,GPIO_NUM_8,GPIO_NUM_15);
 IPAddress ip(192,168,4,1),mask(255,255,255,0);
 if(!WiFi.mode(WIFI_AP)||!WiFi.softAPConfig(ip,ip,mask)||
    !WiFi.softAP("Tab5-RTKNAVI",rtkcfg::data.WEB_AP_PASSWORD,6,0,2)){
  Serial.println("[WEB] AP start failed");cleanup();WiFi.mode(WIFI_OFF);return false;
 }
 httpd_config_t cfg=HTTPD_DEFAULT_CONFIG();
 cfg.stack_size=8192;cfg.task_priority=1;cfg.max_open_sockets=4;cfg.lru_purge_enable=true;
 cfg.recv_wait_timeout=3;cfg.send_wait_timeout=3;
 if(httpd_start(&server,&cfg)!=ESP_OK){cleanup();WiFi.mode(WIFI_OFF);return false;}
 const char* paths[]={"/","/api/state","/api/work","/api/height"};
 for(unsigned i=0;i<4;i++){
  httpd_uri_t u{};u.uri=paths[i];u.method=HTTP_GET;u.handler=i?data:root;
  if(httpd_register_uri_handler(server,&u)!=ESP_OK){cleanup();WiFi.mode(WIFI_OFF);return false;}
 }
 ready=true;Serial.printf("[WEB] Tab5-RTKNAVI: http://%s/ (read only)\n",WiFi.softAPIP().toString().c_str());
 return true;
}
static void publish(uint32_t now){
 if(!ready||xSemaphoreTake(lock,0)!=pdTRUE)return;
 auto v=gnav::live(now);auto r=v.usable?gnav::lineAB.solve(v.pos):abnav::Result{};
 const auto& w=coverpopup::grid;const auto& h=heightpopup::survey;
 if(!haveMaps||now-lastMaps>=1000){
  workRaster(snap->work,w,v.fix,v.pos);
  heightRaster(snap->height,h,heightpopup::range,v.fix,v.pos);
  hstats=h.stats();haveMaps=true;lastMaps=now;
 }
 char clock[24],etaText[24],duration[24];
 escape(snap->field,sizeof(snap->field),w.ready?w.lot:"");
 escape(snap->heightField,sizeof(snap->heightField),h.ready?h.lot:"");
 jstclock::display(clock,sizeof(clock),false);
 auto eta=coverpopup::eta.estimate(now,w.ready&&!w.needsField,coverpopup::session,v.fix,w.fieldArea(),w.area());
 worketa::duration(duration,sizeof(duration),eta);
 worketa::finish(etaText,sizeof(etaText),jstclock::synced,static_cast<int64_t>(time(nullptr)),eta);
 if(eta.state==worketa::State::Complete)strcpy(etaText,"DONE");
 else if(eta.state==worketa::State::TooLong)strcpy(etaText,">24h");
 coverage::PassFrame frame;int pass=0,passes=0;
 if(w.ready&&!w.needsField&&frame.init(w.shape,gnav::lineAB)){
  auto c=frame.count(w.shape,r.valid,r.lane);pass=c.number;passes=c.total;
 }
 char error[32],speed[32],hacc[32],vacc[32],lane[32],rate[32],high[32],low[32],diff[32];
 number(error,sizeof(error),r.valid?r.errorTravel*100:NAN);
 number(speed,sizeof(speed),v.usable?v.speed:NAN);
 number(hacc,sizeof(hacc),v.usable?v.hAcc*100:NAN);
 number(vacc,sizeof(vacc),v.usable?v.vAcc*100:NAN);
 if(r.valid)snprintf(lane,sizeof(lane),"%d",r.lane);else strcpy(lane,"null");
 number(rate,sizeof(rate),eta.state==worketa::State::Ready||eta.state==worketa::State::TooLong?eta.rateAh:NAN);
 number(high,sizeof(high),hstats.measured?hstats.high:NAN);
 number(low,sizeof(low),hstats.measured?hstats.low:NAN);
 number(diff,sizeof(diff),hstats.measured?hstats.high-hstats.low:NAN);
 const char* ws=w.needsField?"RESELECT SHP":w.recording?"REC":coverpopup::armed?"ARM":"OFF";
 const char* hs=h.saving?"SAVING":h.needsField?"RESELECT SHP":h.recording?"REC":h.unsaved?"UNSAVED":"OFF";
 int len=snprintf(snap->json,sizeof(snap->json),
  "{\"fix\":\"%s\",\"clock\":\"%s\",\"error\":%s,\"speed\":%s,\"hacc\":%s,\"vacc\":%s,"
  "\"lane\":%s,\"pass\":%d,\"passes\":%d,\"width\":%.2f,\"field\":\"%s\",\"heightField\":\"%s\","
  "\"workState\":\"%s\",\"heightState\":\"%s\",\"percent\":%.2f,\"done\":%.3f,\"total\":%.3f,\"overlap\":%.3f,"
  "\"left\":%.3f,\"eta\":\"%s\",\"remaining\":\"%s\",\"rate\":%s,"
  "\"high\":%s,\"low\":%s,\"diff\":%s,\"measured\":%u,\"cells\":%u,\"range\":%d}",
  v.fix?"FIX":v.usable?"FLOAT":"NO FIX",clock,error,speed,hacc,vacc,lane,pass,passes,gnav::lineAB.widthCm/100.0,
  snap->field,snap->heightField,ws,hs,w.percent(),w.area()/100.0,w.fieldArea()/100.0,w.overlapArea()/100.0,
  eta.remaining/100.0,etaText,duration,rate,high,low,diff,hstats.measured,hstats.total,heightpopup::range);
 snap->published=len>0&&size_t(len)<sizeof(snap->json);snap->stamp=now;
 xSemaphoreGive(lock);
}
}
#endif
