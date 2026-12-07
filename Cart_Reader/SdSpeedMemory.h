// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>

extern "C" {
extern char __heap_start;
extern char* __brkval;
}

// Conservative instantaneous stack/heap gap, not free-list size.
// Allocations are scoped to a synchronous SD dump.
static inline __attribute__((noinline)) int16_t sdSpeedRamGap() {
  uint8_t marker;
  const uintptr_t stack = reinterpret_cast<uintptr_t>(&marker);
  const uintptr_t heap = reinterpret_cast<uintptr_t>(__brkval ? __brkval : &__heap_start);
  return stack > heap ? int16_t(stack - heap) : 0;
}

static inline void* sdSpeedAlloc(size_t bytes, uint16_t reserve) {
  if (uint32_t(bytes) + reserve + 2 > uint16_t(sdSpeedRamGap())) return nullptr;
  void* p = malloc(bytes);
  if (p && sdSpeedRamGap() < reserve) {
    free(p);
    return nullptr;
  }
  return p;
}

static inline uint32_t* sdSpeedRamTable(const uint32_t* flash, uint16_t reserve) {
  uint32_t* table = static_cast<uint32_t*>(sdSpeedAlloc(1024, reserve));
  if (table) memcpy_P(table, flash, 1024);
  return table;
}
