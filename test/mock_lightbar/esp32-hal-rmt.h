#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
struct rmt_data_t {uint16_t duration0=0,duration1=0;uint8_t level0=0,level1=0;};
constexpr int RMT_TX_MODE=0,RMT_MEM_NUM_BLOCKS_1=1;
static std::vector<rmt_data_t> captured;
static bool rmtInit(int,int,int,uint32_t){return true;}
static bool rmtSetEOT(int,uint8_t){return true;}
static bool rmtTransmitCompleted(int){return true;}
static bool rmtWrite(int,rmt_data_t* data,size_t count,uint32_t){captured.assign(data,data+count);return true;}
