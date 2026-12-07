// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SdCrcAlignedTable.h"

// Probe with the normal allocation, then release it before trying a larger
// block. Never hold two tables at once or assume malloc returns the same
// address twice. Keep the existing sampled 1024-byte post-allocation gap.
template<class Gap, class Alloc, class Release, class Copy>
static uint32_t* sdCrcTryCompactTable(void*& raw, Gap gap, Alloc alloc,
                                     Release release, Copy copy,
                                     SdCrcAlignmentReport& report) {
  raw = nullptr;
  const int16_t before = gap();
  report = {before, -32768, 1};
  if (before < 2048) return nullptr;
  void* block = alloc(1024);
  if (!block) { report.status = 2; return nullptr; }
  const int16_t initialAfter = gap();
  report.after = initialAfter;
  if (initialAfter < 1024) { release(block); report.status = 3; return nullptr; }
  const uint16_t padding = uint16_t((uintptr_t(0) - reinterpret_cast<uintptr_t>(block)) & 255U);
  if (!padding) {
    raw = block; report.status = 4;
    auto* table = static_cast<uint32_t*>(block);
    copy(table);
    return table;
  }
  const uint16_t need = uint16_t(1024 + padding);
  // Include the AVR allocator's two-byte header and the same 1024 B gap.
  if (before < int16_t(need + 1026)) {
    raw = block; report.status = 5; // safe ordinary table
    auto* table = static_cast<uint32_t*>(block);
    copy(table);
    return table;
  }
  release(block);
  if (gap() < int16_t(need + 1026)) { report.status = 1; return nullptr; }
  block = alloc(need);
  if (!block) { report.status = 2; return nullptr; }
  report.after = gap();
  if (report.after < 1024) { release(block); report.status = 3; return nullptr; }
  const uintptr_t address = reinterpret_cast<uintptr_t>(block);
  const uint16_t actual = uint16_t((uintptr_t(0) - address) & 255U);
  if (actual > padding) {
    // Different free-list placement: the whole 1024 B table still fits at
    // the unaligned base, but not at the next page boundary.
    raw = block; report.status = 5;
    auto* table = static_cast<uint32_t*>(block);
    copy(table);
    return table;
  }
  raw = block; report.status = 4;
  auto* table = reinterpret_cast<uint32_t*>(address + actual);
  copy(table);
  return table;
}
