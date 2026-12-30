#pragma once
#include <cstdio>
#include <cstdint>
#include <cstddef>
extern uint32_t mockMillis;
inline uint32_t millis(){return mockMillis++;}
struct MockSerial{template<class... A>void printf(const char*,A...){} void println(const char*){}};
static MockSerial Serial;
