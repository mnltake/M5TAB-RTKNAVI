#pragma once
inline unsigned mockTaskStack=0;
inline int xTaskCreate(void(*)(void*),const char*,unsigned size,void*,int,void*){mockTaskStack=size;return pdPASS;}
inline unsigned uxTaskGetStackHighWaterMark(void*){return mockTaskStack;}
inline void vTaskDelay(unsigned){}
