#pragma once
// Temporary diagnostic. Set RTK_MEMORY_DIAG=0 to remove its UI, sampling and logs.
#ifndef RTK_MEMORY_DIAG
#define RTK_MEMORY_DIAG 1
#endif
#if RTK_MEMORY_DIAG
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <esp_heap_caps.h>
namespace memdiag {
struct Values {
 size_t allocated=0,free=0,minimum=0,largest=0;
};
inline Values read(uint32_t caps){
 multi_heap_info_t info{};
 heap_caps_get_info(&info,caps);
 return {info.total_allocated_bytes,info.total_free_bytes,
         info.minimum_free_bytes,info.largest_free_block};
}
struct Monitor {
 Values internal{},psram{};
 uint32_t sampledAt=0,loggedAt=0;
 bool sampled=false,logged=false;
 bool sample(uint32_t now){
  if(sampled&&now-sampledAt<1000)return false;
  internal=read(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  psram=read(MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
  sampled=true;sampledAt=now;return true;
 }
 bool logDue(uint32_t now){
  if(!sampled||(logged&&now-loggedAt<5000))return false;
  logged=true;loggedAt=now;return true;
 }
};
inline void format(char* out,size_t len,const char* name,const Values& v){
 if(!v.allocated&&!v.free){snprintf(out,len,"%s: unavailable",name);return;}
 snprintf(out,len,"%s: used %lu  free %lu  min %lu  largest %lu KiB",name,
   (unsigned long)(v.allocated/1024),(unsigned long)(v.free/1024),
   (unsigned long)(v.minimum/1024),(unsigned long)(v.largest/1024));
}
}
#endif
