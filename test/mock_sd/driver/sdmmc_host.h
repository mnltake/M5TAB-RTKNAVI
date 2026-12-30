#pragma once
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#define SDMMC_HOST_SLOT_0 0
struct sdmmc_host_t{int slot,max_freq_khz;sd_pwr_ctrl_handle_t pwr_ctrl_handle;};
struct sdmmc_slot_config_t{int width,clk,cmd,d0,d1,d2,d3;};
#define SDMMC_HOST_DEFAULT() sdmmc_host_t{}
#define SDMMC_SLOT_CONFIG_DEFAULT() sdmmc_slot_config_t{}
