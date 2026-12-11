// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Progress uses configured capacity only as an estimate; the byte count
// comes from successful append writes. Never present completion early.
static inline uint32_t nesDumpExpectedBytesP54(uint8_t prgIndex,
    uint8_t chrIndex, uint8_t header) {
  if (prgIndex > 15 || chrIndex > 15) return 0;
  return header + (16384UL << prgIndex) +
      (chrIndex ? (4096UL << chrIndex) : 0UL);
}

struct NesSdDumpP54 {
  uint32_t expected, written, raw, next, step;
  bool fast;
  void begin(uint32_t total, uint8_t header, bool empty) {
    expected = total;
    written = header;
    raw = 0xffffffffUL;
    // Small NES carts already finish almost immediately. Retain only
    // start/end display there; larger dumps report at four-star boundaries.
    step = total >= 131072UL ? (total / 20UL) * 4UL : 0;
    next = step;
    fast = empty && total > header;
  }
  bool advance512() {
    written += 512UL;
    if (!step || next >= step * 5UL || written < next) return false;
    // At most four intermediate refreshes, even on odd-sized carts.
    do { next += step; } while (next < step * 5UL && written >= next);
    return written < step * 5UL;
  }
  bool supplied(uint32_t position, uint32_t size, uint8_t header) const {
    return fast && written > header && written == expected &&
           position == written && size == written;
  }
};
