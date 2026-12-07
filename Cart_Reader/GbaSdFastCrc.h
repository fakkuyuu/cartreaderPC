// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

#if defined(__AVR_ATmega2560__)
extern "C" uint32_t gbaSdFastCrcFlash512(const uint8_t*, uint32_t, const uint32_t*);
#endif

// Raw, uncomplemented CRC; accept only a complete successful sector write.
struct GbaSdFastCrcState {
  uint32_t raw = 0xffffffffUL;
  uint32_t bytes = 0;
  uint8_t paddingByte = 0;

  template<class File, class Update>
  bool write(File& file, uint8_t* data, uint32_t address, uint32_t total,
             bool pad, Update update) {
    if (address != bytes || address > total || total - address < 512 ||
        (total & 511UL)) return false;
    // Match upstream: final 256 bytes repeat byte 0x1fffeff.
    if (pad && total - address == 512) {
      paddingByte = data[255];
      memset(data + 256, paddingByte, 256);
    }
    if (file.write(data, 512) != 512 || file.getWriteError()) return false;
    raw = update(data, raw);
    bytes += 512;
    return true;
  }

  template<class File>
  bool closeComplete(File& file, uint32_t total) const {
    const bool valid = total != 0 && bytes == total &&
        file.curPosition() == total && file.fileSize() == total;
    // Check sync, pending write errors and close independently. Always close.
    const bool synced = file.sync();
    const bool clean = !file.getWriteError();
    const bool closed = file.close();
    return valid && synced && clean && closed;
  }
};
