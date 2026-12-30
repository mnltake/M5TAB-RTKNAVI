#pragma once
#include "RainData.h"
#include "RuntimeConfig.h"
#include <atomic>
namespace rain {
static QueueHandle_t jobs=nullptr,replies=nullptr;
static std::atomic<bool> busy{false};
static bool begin(){
 jobs=xQueueCreate(1,sizeof(Job));replies=xQueueCreate(1,sizeof(Reply));
 if(jobs&&replies)return true;if(jobs)vQueueDelete(jobs);if(replies)vQueueDelete(replies);jobs=replies=nullptr;return false;
}
static Status submit(Job j){
 if(!std::isfinite(j.lat)||!std::isfinite(j.lon)||std::abs(j.lat)>90||std::abs(j.lon)>180)return Status::NoPosition;
 if(!rtkcfg::rainReady()||!worklog::safeText(rtkcfg::data.yahoo_api_appid))return Status::NoAppId;
 if(!worklog::nowMs())return Status::NoTime;
#if RTK_ENABLE_MODEM
 if(netState.load()!=NET_STREAM)return Status::Offline;
 if(!jobs||busy.exchange(true))return Status::Busy;
 if(xQueueSend(jobs,&j,0)!=pdTRUE){busy.store(false);return Status::Busy;}
 return Status::Pending;
#else
 return Status::Offline;
#endif
}
static bool poll(Reply& r){return replies&&xQueueReceive(replies,&r,0)==pdTRUE;}
static void done(const Reply& r){
 if(replies)xQueueOverwrite(replies,&r);busy.store(false);
 Serial.printf("[RAIN] status=%u HTTP=%d\n",unsigned(r.status),r.http);
}
}
