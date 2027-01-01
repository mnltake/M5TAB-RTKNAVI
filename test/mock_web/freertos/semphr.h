#pragma once
#include <cstdlib>
#define pdTRUE 1
#define pdMS_TO_TICKS(x) (x)
using SemaphoreHandle_t=void*;
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return malloc(1);}
inline int xSemaphoreTake(SemaphoreHandle_t,unsigned){return pdTRUE;}
inline void xSemaphoreGive(SemaphoreHandle_t){}
inline void vSemaphoreDelete(SemaphoreHandle_t p){free(p);}
