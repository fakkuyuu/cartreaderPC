// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Only the ordinary, automatically sized HuCARD/TurboChip read-only
// detection path may keep the bus initialized. Flash, SFII and forced
// sizes retain both hardware resets. The caller also restricts hardware.
static inline bool pceCanReuseSdReadState(bool ordinary, bool forced,
    uint32_t kib, uint8_t ddrf, uint8_t ddrk, uint8_t ddrl, uint8_t ddrh,
    uint8_t ddrc, uint8_t portl, uint8_t porth, uint8_t portc) {
  if (!ordinary || forced) return false;
  switch (kib) {
    case 16: case 32: case 128: case 256: case 384:
    case 512: case 768: case 1024: break;
    default: return false;
  }
  // A0..A19 and CS are outputs; data and IRQ are inputs with pull-ups.
  // Reset and WR remain high; CS and RD remain low after size detection.
  return ddrf == 0xff && ddrk == 0xff && (ddrl & 0x1f) == 0x1f &&
         (ddrh & 0x39) == 0x29 && ddrc == 0 && portc == 0xff &&
         !(portl & 0x10) && (porth & 0x39) == 0x31;
}
