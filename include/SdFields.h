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
namespace sdfields {
// Native SDMMC slot 0 (IOMUX) and LDO VO4, as in the Tab5 BSP.
constexpr const char* MOUNT_PATH="/shpsd";
static sd_pwr_ctrl_handle_t sdPower=nullptr;
static bool unmountFault=false;
struct Request{double lat,lon;uint32_t token;int64_t timestamp;workprofile::Selection selected;};
struct Response{uint32_t token;fields::Result result;worklog::Status logStatus=worklog::Status::None;};
using LogSubmit=worklog::Status(*)(uint32_t,const fields::Result&,int64_t,workprofile::Selection);
static LogSubmit submitLog=nullptr;
static QueueHandle_t requests=nullptr,responses=nullptr;
static bool started=false;
static bool request(double lat,double lon,uint32_t token,int64_t timestamp=0,workprofile::Selection selected={}){
 if(!started)return false;
 Request r{lat,lon,token,timestamp,selected};return xQueueSend(requests,&r,0)==pdTRUE;
}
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
static constexpr unsigned SHP_TASK_STACK_BYTES=24*1024;
static void task(void*){
 // Only this worker accesses these buffers. The FreeRTOS queue copies the
 // completed response before the next request; no shared mutable pointer.
 static Response r;
 static fields::Result scratch;
 for(;;){
  Request q;if(xQueueReceive(requests,&q,portMAX_DELAY)!=pdTRUE)continue;
  r.token=q.token;r.logStatus=worklog::Status::None;readCardInto(q.lat,q.lon,r.result,scratch);
  if(submitLog){r.logStatus=submitLog(q.token,r.result,q.timestamp,q.selected);Serial.printf("[WORK] SHP #%lu: %s\n",(unsigned long)q.token,worklog::statusName(r.logStatus));}
  xQueueOverwrite(responses,&r);
  Serial.printf("[SHP] SD query status=%u matches=%lu stack min-free=%lu bytes\n",unsigned(r.result.status),(unsigned long)r.result.matches,(unsigned long)uxTaskGetStackHighWaterMark(nullptr));
 }
}
static bool begin(LogSubmit submit=nullptr){
 submitLog=submit;
 requests=xQueueCreate(1,sizeof(Request));responses=xQueueCreate(1,sizeof(Response));
 if(!requests||!responses){if(requests)vQueueDelete(requests);if(responses)vQueueDelete(responses);requests=responses=nullptr;return false;}
 started=xTaskCreate(task,"shp_sd",SHP_TASK_STACK_BYTES,nullptr,1,nullptr)==pdPASS;
 if(!started){vQueueDelete(requests);vQueueDelete(responses);requests=responses=nullptr;}
 return started;
}
}
