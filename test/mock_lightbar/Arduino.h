#pragma once
#include <stdint.h>
#include <stddef.h>
struct MockSerial {void println(const char*){}};
static MockSerial Serial;
