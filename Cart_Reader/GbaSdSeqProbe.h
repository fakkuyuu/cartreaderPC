// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Every burst is 512 B aligned and never crosses a 128 KiB boundary.
// Check the initial four blocks and both sides of each boundary in full.
static inline bool gbaSdSeqFullProbe(uint32_t address) {
  const uint32_t within = address & 0x1ffffUL;
  return address < 2048UL || within == 0 || within == 0x1fe00UL;
}

static inline uint16_t gbaSdSeqWord(const uint8_t* data, uint16_t offset) {
  return uint16_t(data[offset]) | (uint16_t(data[offset + 1]) << 8);
}

template <class Read>
static bool gbaSdSeqVerify(const uint8_t* data, uint32_t address, bool full, Read readWord) {
  if (address & 511UL) return false;
  if (full) {
    for (uint16_t offset = 0; offset < 512; offset += 2)
      if (readWord(address + offset) != gbaSdSeqWord(data, offset)) return false;
    return true;
  }
  // First, quarter, middle, three-quarter and last word.
  return readWord(address) == gbaSdSeqWord(data, 0) &&
         readWord(address + 126) == gbaSdSeqWord(data, 126) &&
         readWord(address + 254) == gbaSdSeqWord(data, 254) &&
         readWord(address + 382) == gbaSdSeqWord(data, 382) &&
         readWord(address + 510) == gbaSdSeqWord(data, 510);
}
