#pragma once
inline int xTaskCreate(void(*)(void*),const char*,unsigned,void*,int,void*){return pdPASS;}
inline void vTaskDelay(unsigned){}
