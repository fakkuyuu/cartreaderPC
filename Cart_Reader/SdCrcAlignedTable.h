// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Reserve at most 255 extra bytes only for a readback-scoped RAM table.
// The caller must free the original allocation, not the aligned pointer.
// Match the existing 1024-byte minimum sampled heap/stack gap after malloc.
template<class Gap, class Alloc, class Release, class Copy>
static uint32_t* sdCrcTryAlignedTable(void*& raw, Gap gap, Alloc alloc,
                                     Release release, Copy copy) {
  raw = nullptr;
  if (gap() < 2306) return nullptr;
  void* block = alloc(1024 + 255);
  if (!block) return nullptr;
  if (gap() < 1024) {
    release(block);
    return nullptr;
  }
  const uintptr_t address = reinterpret_cast<uintptr_t>(block);
  uint32_t* table = reinterpret_cast<uint32_t*>((address + 255U) & ~uintptr_t(255U));
  copy(table);
  raw = block;
  return table;
}

static inline bool sdCrcCanUseAligned(const uint32_t* table, bool fastestSpi) {
  return table && fastestSpi && !(reinterpret_cast<uintptr_t>(table) & 255U);
}
