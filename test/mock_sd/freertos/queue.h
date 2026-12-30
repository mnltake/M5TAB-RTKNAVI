#pragma once
using QueueHandle_t=void*;
inline QueueHandle_t xQueueCreate(int,unsigned){return reinterpret_cast<void*>(1);}
inline int xQueueSend(QueueHandle_t,const void*,unsigned){return pdTRUE;}
inline int xQueueReceive(QueueHandle_t,void*,unsigned){return 0;}
inline int xQueueOverwrite(QueueHandle_t,const void*){return pdTRUE;}
inline void vQueueDelete(QueueHandle_t){}
