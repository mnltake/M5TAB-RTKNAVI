#pragma once
#include <cassert>
#include "driver/sdmmc_host.h"
#include "sdmmc_cmd.h"
struct esp_vfs_fat_sdmmc_mount_config_t{bool format_if_mount_failed;int max_files,allocation_unit_size;};
inline int mount4=ESP_OK,mount1=ESP_OK,unmountErr=ESP_OK;
inline unsigned calls4=0,calls1=0,unmounts=0;
inline sdmmc_card_t fakeCard;
inline bool mounted=false;
inline esp_err_t esp_vfs_fat_sdmmc_mount(const char*,const sdmmc_host_t* host,const sdmmc_slot_config_t* slot,const esp_vfs_fat_sdmmc_mount_config_t* cfg,sdmmc_card_t** card){
 assert(!mounted&&host->slot==0&&host->pwr_ctrl_handle&&!cfg->format_if_mount_failed);
 assert(slot->clk==43&&slot->cmd==44&&slot->d0==39&&slot->d1==40&&slot->d2==41&&slot->d3==42);
 int e;
 if(slot->width==4){assert(host->max_freq_khz==20000);++calls4;e=mount4;}
 else{assert(slot->width==1&&host->max_freq_khz==5000);++calls1;e=mount1;}
 if(e==ESP_OK){mounted=true;*card=&fakeCard;}
 return e;
}
inline esp_err_t esp_vfs_fat_sdcard_unmount(const char*,sdmmc_card_t* card){
 assert(mounted&&card==&fakeCard);++unmounts;mounted=false;return unmountErr;
}
