#pragma once
#include <stddef.h>
#include <stdint.h>
#include <cassert>
#define MALLOC_CAP_INTERNAL 1u
#define MALLOC_CAP_8BIT 2u
#define MALLOC_CAP_SPIRAM 4u
struct multi_heap_info_t {size_t total_allocated_bytes,total_free_bytes,minimum_free_bytes,largest_free_block;};
static unsigned heapCalls=0;
inline void heap_caps_get_info(multi_heap_info_t* info,uint32_t caps){
 ++heapCalls;
 if(caps==(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT))*info={102400,204800,10240,51200};
 else{assert(caps==(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));*info={2048000,10240000,512000,1024000};}
}
