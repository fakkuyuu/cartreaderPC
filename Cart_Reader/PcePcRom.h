// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Reconstructed phase 44 mapping helper. File offsets are independent of
// the selected mapper bank and retain the phase 43 ROM layout.
struct PcePcRomLocation {
  uint32_t address;
  uint8_t bank; // 0xff: fixed window, otherwise SF2 bank 0..3
};

static inline bool pcePcRomSizeSupported(uint32_t kib) {
  switch (kib) {
    case 16: case 32: case 128: case 256: case 384:
    case 512: case 768: case 1024: case 2560: return true;
    default: return false;
  }
}

static inline PcePcRomLocation pcePcRomLocation(uint16_t kib, uint32_t offset) {
  if (kib == 384 && offset >= 0x40000UL)
    return {uint32_t(offset + 0x40000UL), 0xff};
  if (kib == 2560 && offset >= 0x80000UL) {
    const uint32_t relative = offset - 0x80000UL;
    return {uint32_t(0x80000UL + (relative & 0x7ffffUL)), uint8_t(relative >> 19)};
  }
  return {offset, 0xff};
}
