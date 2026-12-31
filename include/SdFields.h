#pragma once
// Independent SD worker; no USB MSC client, no SD file I/O in GNSS/UI loop.
#include <Arduino.h>
#include <driver/sdmmc_host.h>
#include <driver/gpio.h>
#include <esp_vfs_fat.h>
#include <sdmmc_cmd.h>
#include <sd_pwr_ctrl_by_on_chip_ldo.h>
#include <esp_err.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
#include "SdFieldRead.h"
#include "WorkHistoryData.h"
#include "RuntimeConfig.h"
#include "HeightMap.h"
#include <sys/stat.h>
#include <cerrno>
namespace sdfields {
// Native SDMMC slot 0 (IOMUX) and LDO VO4, as in the Tab5 BSP.
constexpr const char* MOUNT_PATH="/shpsd";
static sd_pwr_ctrl_handle_t sdPower=nullptr;
static bool unmountFault=false;
struct Request{double lat,lon;uint32_t token;int64_t timestamp;workprofile::Selection selected;const heightmap::Survey* height=nullptr;};
struct Response{uint32_t token;fields::Result result;worklog::Status logStatus=worklog::Status::None;};
using LogSubmit=worklog::Status(*)(uint32_t,const fields::Result&,int64_t,workprofile::Selection);
static LogSubmit submitLog=nullptr;
static QueueHandle_t requests=nullptr,responses=nullptr,heightResponses=nullptr;
static bool started=false;
static bool request(double lat,double lon,uint32_t token,int64_t timestamp=0,workprofile::Selection selected={}){
 if(!started)return false;
 Request r{lat,lon,token,timestamp,selected};return xQueueSend(requests,&r,0)==pdTRUE;
}
// The main task freezes the survey while this pointer is queued/read.
static bool requestHeight(uint32_t token,int64_t stamp,const heightmap::Survey* h){
 if(!started||!h)return false;
 Request r{};r.token=token;r.timestamp=stamp;r.height=h;return xQueueSend(requests,&r,0)==pdTRUE;
}
static bool pollHeight(heightmap::SaveReply& r){return heightResponses&&xQueueReceive(heightResponses,&r,0)==pdTRUE;}
static bool poll(Response& r){return responses&&xQueueReceive(responses,&r,0)==pdTRUE;}
static esp_err_t mountCard(const char* path,int width,int khz,sdmmc_card_t** card){
 sdmmc_host_t host=SDMMC_HOST_DEFAULT();
 host.slot=SDMMC_HOST_SLOT_0;host.max_freq_khz=khz;host.pwr_ctrl_handle=sdPower;
 sdmmc_slot_config_t slot=SDMMC_SLOT_CONFIG_DEFAULT();
 slot.width=width;slot.clk=GPIO_NUM_43;slot.cmd=GPIO_NUM_44;
 slot.d0=GPIO_NUM_39;slot.d1=GPIO_NUM_40;slot.d2=GPIO_NUM_41;slot.d3=GPIO_NUM_42;
 esp_vfs_fat_sdmmc_mount_config_t config{};
 config.format_if_mount_failed=false;config.max_files=5;config.allocation_unit_size=16*1024;
 Serial.printf("[SHP] SDMMC slot 0 %d-bit %d kHz, LDO4\n",width,khz);
 esp_err_t err=esp_vfs_fat_sdmmc_mount(path,&host,&slot,&config,card);
 Serial.printf("[SHP] SDMMC mount: %s (0x%x)\n",esp_err_to_name(err),unsigned(err));
 return err;
}
// One shared SD host/LDO and mount policy. Configuration runs synchronously
// before the SHP worker starts; afterward only the SHP worker owns the SD bus.
static rtkcfg::Status mountShared(const char* path,sdmmc_card_t** card){
 using C=rtkcfg::Status;
 *card=nullptr;
 if(unmountFault){Serial.println("[SD] Previous unmount failed; restart Tab5");return C::IOError;}
 if(!sdPower){
  sd_pwr_ctrl_ldo_config_t cfg{};cfg.ldo_chan_id=4;
  esp_err_t err=sd_pwr_ctrl_new_on_chip_ldo(&cfg,&sdPower);
  Serial.printf("[SD] SD LDO4: %s (0x%x)\n",esp_err_to_name(err),unsigned(err));
  if(err!=ESP_OK){sdPower=nullptr;return C::NoSD;}
 }
 esp_err_t err=mountCard(path,4,20000,card);
 if(err!=ESP_OK&&err!=ESP_FAIL){
  *card=nullptr;vTaskDelay(pdMS_TO_TICKS(100));err=mountCard(path,1,5000,card);
 }
 if(err!=ESP_OK||!*card)return err==ESP_FAIL?C::BadFilesystem:C::NoSD;
 return C::Ready;
}
static bool unmountShared(const char* path,sdmmc_card_t* card){
 esp_err_t err=esp_vfs_fat_sdcard_unmount(path,card);
 if(err==ESP_OK)return true;
 unmountFault=true;Serial.printf("[SD] SD unmount: %s\n",esp_err_to_name(err));return false;
}
static rtkcfg::Report loadConfig(const char* path=MOUNT_PATH){
 using namespace rtkcfg;
 using C=rtkcfg::Status;
 // Never read or alter runtime settings after SD/network/BLE workers start.
 if(started)return {C::IOError,0,"SD worker already started"};
 data=Settings{};report={C::NotRead,0,""};
 sdmmc_card_t* card=nullptr;
 C status=mountShared(path,&card);
 if(status!=C::Ready){report={status,0,"mount"};return report;}
 char filename[256];
 int n=snprintf(filename,sizeof(filename),"%s/config.ini",path);
 // Candidate is static to avoid keeping two large settings objects on the
 // Arduino loop-task stack during file parsing. Published only after unmount.
 static Settings candidate;
 candidate=Settings{};
 Report result=n<0||n>=int(sizeof(filename))?Report{C::IOError,0,"path"}:readFile(filename,candidate);
 if(!unmountShared(path,card))result={C::IOError,0,"unmount"};
 if(result.status==C::Ready)data=candidate;
 candidate=Settings{};report=result;return report;
}
static void readCardInto(double lat,double lon,fields::Result& r,fields::Result& scratch,const char* path=MOUNT_PATH){
 using namespace fields;
 using C=rtkcfg::Status;
 r.reset();sdmmc_card_t* card=nullptr;
 C st=mountShared(path,&card);
 if(st!=C::Ready){
  r.status=st==C::IOError?Status::IOError:st==C::BadFilesystem?Status::BadFilesystem:Status::NoSD;return;
 }
 sdmmc_card_print_info(stdout,card);
 searchInto(path,lat,lon,r,scratch);
 if(!unmountShared(path,card))r.status=Status::IOError;
}
// Host/test convenience. The worker uses the caller-owned buffers below.
static fields::Result readCard(double lat,double lon,const char* path=MOUNT_PATH){
 fields::Result r,scratch;readCardInto(lat,lon,r,scratch,path);return r;
}
// CSV and SHP share one SD worker. No SD operations in the UI/GNSS loop.
static bool writeHeightFile(const heightmap::Survey& survey,int64_t stamp,char* name,size_t nameLen,const char* root=MOUNT_PATH){
 name[0]=0;
 if(!survey.ready||!survey.measured)return false;
 char dir[192];int n=snprintf(dir,sizeof(dir),"%s/HEIGHT",root);
 if(n<0||n>=int(sizeof(dir)))return false;
 struct stat st{};
 if(mkdir(dir,0777)!=0&&(stat(dir,&st)!=0||!S_ISDIR(st.st_mode)))return false;
 char finalPath[256],tempPath[256],base[96];bool found=false;
 for(unsigned i=0;i<100;i++){
  n=snprintf(base,sizeof(base),"height_%lu_%lld_%02u.csv",(unsigned long)survey.record,(long long)stamp,i);
  if(n<0||n>=int(sizeof(base)))return false;
  n=snprintf(finalPath,sizeof(finalPath),"%s/%s",dir,base);
  if(n<0||n>=int(sizeof(finalPath)))return false;
  n=snprintf(tempPath,sizeof(tempPath),"%s.tmp",finalPath);
  if(n<0||n>=int(sizeof(tempPath)))return false;
  if(stat(finalPath,&st)!=0&&errno==ENOENT&&stat(tempPath,&st)!=0&&errno==ENOENT){found=true;break;}
 }
 if(!found)return false;
 FILE* f=fopen(tempPath,"wb");if(!f)return false;
 bool ok=heightmap::writeCsv(f,survey);
 if(fflush(f)!=0)ok=false;
 if(fclose(f)!=0)ok=false;
 if(ok&&rename(tempPath,finalPath)==0){snprintf(name,nameLen,"%s",base);return true;}
 remove(tempPath);return false;
}
static heightmap::SaveReply saveHeightCard(uint32_t token,int64_t stamp,const heightmap::Survey& survey,const char* root=MOUNT_PATH){
 heightmap::SaveReply reply;reply.token=token;reply.status=heightmap::SaveStatus::Failed;
 sdmmc_card_t* card=nullptr;
 if(mountShared(root,&card)!=rtkcfg::Status::Ready)return reply;
 bool ok=writeHeightFile(survey,stamp,reply.filename,sizeof(reply.filename),root);
 if(!unmountShared(root,card))ok=false;
 if(ok)reply.status=heightmap::SaveStatus::Saved;
 return reply;
}
static constexpr unsigned SHP_TASK_STACK_BYTES=24*1024;
static void task(void*){
 // Only this worker accesses these buffers. The FreeRTOS queue copies the
 // completed response before the next request; no shared mutable pointer.
 static Response r;
 static fields::Result scratch;
 for(;;){
  Request q;if(xQueueReceive(requests,&q,portMAX_DELAY)!=pdTRUE)continue;
  if(q.height){
   auto h=saveHeightCard(q.token,q.timestamp,*q.height);
   xQueueOverwrite(heightResponses,&h);
   Serial.printf("[HEIGHT] export #%lu %s %s\n",(unsigned long)q.token,h.status==heightmap::SaveStatus::Saved?"saved":"failed",h.filename);
   continue;
  }
  r.token=q.token;r.logStatus=worklog::Status::None;readCardInto(q.lat,q.lon,r.result,scratch);
  if(submitLog){r.logStatus=submitLog(q.token,r.result,q.timestamp,q.selected);Serial.printf("[WORK] SHP #%lu: %s\n",(unsigned long)q.token,worklog::statusName(r.logStatus));}
  xQueueOverwrite(responses,&r);
  Serial.printf("[SHP] SD query status=%u matches=%lu stack min-free=%lu bytes\n",unsigned(r.result.status),(unsigned long)r.result.matches,(unsigned long)uxTaskGetStackHighWaterMark(nullptr));
 }
}
static bool begin(LogSubmit submit=nullptr){
 submitLog=submit;
 requests=xQueueCreate(1,sizeof(Request));responses=xQueueCreate(1,sizeof(Response));
 heightResponses=xQueueCreate(1,sizeof(heightmap::SaveReply));
 if(!requests||!responses||!heightResponses){if(requests)vQueueDelete(requests);if(responses)vQueueDelete(responses);if(heightResponses)vQueueDelete(heightResponses);requests=responses=heightResponses=nullptr;return false;}
 started=xTaskCreate(task,"shp_sd",SHP_TASK_STACK_BYTES,nullptr,1,nullptr)==pdPASS;
 if(!started){vQueueDelete(requests);vQueueDelete(responses);vQueueDelete(heightResponses);requests=responses=heightResponses=nullptr;}
 return started;
}
}

