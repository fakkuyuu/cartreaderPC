// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Caller must check 512-byte alignment and latch upper address bytes.
// Compare the identical word indices as the phase 9 verification path.
static inline uint16_t gbaSdIndexedWord(const uint8_t* p) {
  return uint16_t(p[0]) | (uint16_t(p[1]) << 8);
}

template<class Read>
static bool gbaSdSeqVerifyIndexed(const uint8_t* data, bool full, Read readWord) {
  if (full) {
    uint8_t low = 0;
    do {
      if (readWord(low) != gbaSdIndexedWord(data)) return false;
      data += 2;
    } while (++low);
    return true;
  }
  return readWord(0) == gbaSdIndexedWord(data) &&
         readWord(63) == gbaSdIndexedWord(data + 126) &&
         readWord(127) == gbaSdIndexedWord(data + 254) &&
         readWord(191) == gbaSdIndexedWord(data + 382) &&
         readWord(255) == gbaSdIndexedWord(data + 510);
}
