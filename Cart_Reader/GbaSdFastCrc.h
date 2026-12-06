// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>

#if defined(__AVR_ATmega2560__)
extern "C" uint32_t gbaSdFastCrcFlash512(const uint8_t*, uint32_t, const uint32_t*);
extern "C" uint32_t gbaSdFastCrcSend512(const uint8_t*, uint8_t*, uint32_t, const uint32_t*);
#endif

// Track the exact final file bytes, never the next (unverified) prefetched
// sector. Only commit after a complete write; reset on sequential rewind.
struct GbaSdFastCrcState {
  uint32_t raw, bytes;
  uint8_t paddingByte;
  void reset() { raw = 0xffffffffUL; bytes = 0; paddingByte = 0; }
  bool prepare(uint8_t* data, uint32_t address, uint32_t total, bool pad) {
    if (address != bytes || address > total || total - address < 512 ||
        (total & 511UL)) return false;
    // On a padded 32 MiB EEPROM cart the final 256 bytes repeat the byte
    // at 0x1fffeff. Probe the original sector before applying this fix.
    if (pad && total - address == 512) {
      paddingByte = data[255];
      memset(data + 256, paddingByte, 256);
    }
    return true;
  }
  void accept(uint32_t nextRaw) { raw = nextRaw; bytes += 512; }
  bool complete(uint32_t total) const { return total != 0 && bytes == total; }
};
