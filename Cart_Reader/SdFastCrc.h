// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

#if defined(__AVR_ATmega2560__)
// Shared 512-byte Flash-table CRC kernel. Retain the original symbol and
// binary implementation so the phase 21 AVR tests remain applicable.
extern "C" uint32_t gbaSdFastCrcFlash512(const uint8_t*, uint32_t, const uint32_t*);
#endif

// CRC is raw (uncomplemented), including the valid value zero. Commit only
// after a complete write; rewind must reset both the CRC and byte count.
struct SdFastCrcState {
  uint32_t raw, bytes;
  void reset() { raw = 0xffffffffUL; bytes = 0; }
  bool canAccept512(uint32_t address, uint32_t total) const {
    return address == bytes && address <= total && total - address >= 512 &&
           !(total & 511UL);
  }
  void accept(uint32_t nextRaw) { raw = nextRaw; bytes += 512; }
  bool complete(uint32_t total) const { return total != 0 && bytes == total; }
  template<class File>
  bool closeComplete(File& file, uint32_t total) const {
    const bool valid = complete(total) && file.curPosition() == total &&
                       file.fileSize() == total;
    // Always attempt the checked close, even when the size was invalid.
    const bool closed = file.closePhysicalDumpChecked();
    return valid && closed;
  }
};
