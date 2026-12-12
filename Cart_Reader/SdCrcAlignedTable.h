// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Diagnostic values are captured before any logging. -32768 means unmeasured.
struct SdCrcAlignmentReport {
  int16_t before, after;
  uint8_t status; // 0 not attempted, 1 low gap, 2 malloc failed, 3 low post-gap, 4 ready
};

// Reserve at most 255 extra bytes only for a readback-scoped RAM table.
// The caller must free the original allocation, not the aligned pointer.
// Match the existing 1024-byte minimum sampled heap/stack gap after malloc.
template<class Gap, class Alloc, class Release, class Copy>
static uint32_t* sdCrcTryAlignedTable(void*& raw, Gap gap, Alloc alloc,
                                     Release release, Copy copy,
                                     SdCrcAlignmentReport* report = nullptr) {
  raw = nullptr;
  const int16_t before = gap();
  if (report) *report = {before, -32768, 1};
  if (before < 2306) return nullptr;
  void* block = alloc(1024 + 255);
  if (!block) {
    if (report) report->status = 2;
    return nullptr;
  }
  const int16_t after = gap();
  if (report) { report->after = after; report->status = 3; }
  if (after < 1024) {
    release(block);
    return nullptr;
  }
  const uintptr_t address = reinterpret_cast<uintptr_t>(block);
  uint32_t* table = reinterpret_cast<uint32_t*>((address + 255U) & ~uintptr_t(255U));
  copy(table);
  raw = block;
  if (report) report->status = 4;
  return table;
}

static inline bool sdCrcCanUseAligned(const uint32_t* table, bool fastestSpi) {
  return table && fastestSpi && !(reinterpret_cast<uintptr_t>(table) & 255U);
}
