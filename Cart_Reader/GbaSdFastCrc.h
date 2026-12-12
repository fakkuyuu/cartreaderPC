// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SdFastCrc.h"
#include <string.h>

#if defined(__AVR_ATmega2560__)
extern "C" uint32_t gbaSdFastCrcSend512(const uint8_t*, uint8_t*, uint32_t, const uint32_t*);
extern "C" uint32_t gbaSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint32_t, const uint32_t*);
#endif

// GBA-specific final-sector padding, after the original sequential probe.
struct GbaSdFastCrcState : SdFastCrcState {
  uint8_t paddingByte;
  void reset() { SdFastCrcState::reset(); paddingByte = 0; }
  bool prepare(uint8_t* data, uint32_t address, uint32_t total, bool pad) {
    if (!canAccept512(address, total)) return false;
    // On a padded 32 MiB EEPROM cart the final 256 bytes repeat the byte
    // at 0x1fffeff. Probe the original sector before applying this fix.
    if (pad && total - address == 512) {
      paddingByte = data[255];
      memset(data + 256, paddingByte, 256);
    }
    return true;
  }
};
