#pragma once
#include "WorkHistoryData.h"
#include "RuntimeConfig.h"
#include <Arduino.h>
#include <freertos/queue.h>
#include <sys/time.h>
namespace worklog {
struct Job {uint32_t token; int64_t timeMs; workprofile::Selection selected; char lot[128];};
struct Reply {uint32_t token; Status status;};
static QueueHandle_t jobs=nullptr,replies=nullptr;
static bool begin(){
 jobs=xQueueCreate(4,sizeof(Job));replies=xQueueCreate(4,sizeof(Reply));
 if(jobs&&replies)return true;
 if(jobs)vQueueDelete(jobs);if(replies)vQueueDelete(replies);jobs=replies=nullptr;return false;
}
static int64_t nowMs(){
 timeval tv{};gettimeofday(&tv,nullptr);
 return tv.tv_sec>=1577836800LL?int64_t(tv.tv_sec)*1000+tv.tv_usec/1000:0;
}
static bool configured(){
 return rtkcfg::historyReady()&&safeText(rtkcfg::data.influxdb_token)&&safeText(rtkcfg::data.influxdb_org)&&safeText(rtkcfg::data.influxdb_database)
  &&safeText(rtkcfg::data.influxdb_measurement);
}
static Status submit(uint32_t token,const fields::Result& field,int64_t timestamp,workprofile::Selection selected){
 Status s=eligibility(field);
 if(s!=Status::Pending)return s;
 if(!configured()||!workprofile::valid(selected))return Status::NotConfigured;
 if(!timestamp)return Status::NoTime;
#if RTK_ENABLE_MODEM
 if(netState.load()!=NET_STREAM)return Status::Offline;
 if(!jobs)return Status::QueueFull;
 Job j{};j.token=token;j.timeMs=timestamp;j.selected=selected;memcpy(j.lot,field.lot,sizeof(j.lot));
 if(xQueueSend(jobs,&j,0)!=pdTRUE)return Status::QueueFull;
 return Status::Pending;
#else
 return Status::Offline;
#endif
}
static bool poll(Reply& r){return replies&&xQueueReceive(replies,&r,0)==pdTRUE;}
static void done(uint32_t token,Status status){
 Reply r{token,status};
 if(replies&&xQueueSend(replies,&r,0)!=pdTRUE){Reply old;xQueueReceive(replies,&old,0);xQueueSend(replies,&r,0);}
 Serial.printf("[WORK] SHP #%lu %s\n",(unsigned long)token,statusName(status));
}
}
