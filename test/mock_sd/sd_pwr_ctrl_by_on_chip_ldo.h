#pragma once
#include "esp_err.h"
using sd_pwr_ctrl_handle_t=void*;
struct sd_pwr_ctrl_ldo_config_t{int ldo_chan_id;};
inline unsigned powerCalls=0;
inline esp_err_t sd_pwr_ctrl_new_on_chip_ldo(const sd_pwr_ctrl_ldo_config_t* c,sd_pwr_ctrl_handle_t* h){
 if(c->ldo_chan_id!=4)return ESP_ERR_INVALID_STATE;
 ++powerCalls;*h=reinterpret_cast<void*>(1);return ESP_OK;
}
