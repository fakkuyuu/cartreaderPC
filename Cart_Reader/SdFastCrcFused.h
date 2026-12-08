// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SdFastCrc.h"

#if defined(__AVR_ATmega2560__)
extern "C" uint32_t sdFastCrcSumFlash512(const uint8_t*, uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t snesSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                         uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t gbSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                       uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t mdSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                       uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t mdSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                          uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t snesSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                          uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t gbSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                          uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t n64SdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                          uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t n64SdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                        uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t pceRawSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                         uint32_t, const uint32_t*, const uint8_t*);
extern "C" uint32_t pceSwapSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                          uint32_t, const uint32_t*, const uint8_t*);
extern "C" uint32_t pceRawSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                            uint32_t, const uint32_t*, const uint8_t*);
extern "C" uint32_t pceSwapSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                             uint32_t, const uint32_t*, const uint8_t*);
extern "C" uint32_t wsSdFastCrcSend512(const uint8_t*, uint8_t*, uint16_t,
                                      uint32_t, const uint32_t*, uint16_t*);
extern "C" uint32_t wsSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint16_t,
                                         uint32_t, const uint32_t*, uint16_t*);
#endif

// No global CRC observer: explicitly opt in to a new sequential physical
// ROM, before preallocation. The existing 512/1024 B writes stay intact.
struct SdRomFastStream : SdFastCrcState {
  uint32_t total = 0;
  uint16_t sum = 0;
  template<class File>
  bool begin(File& file, uint32_t size) {
    total = 0; sum = 0; reset();
    if (!size || (size & 511UL) || file.isPc() || !file.isOpen() ||
        !file.isFile() || file.curPosition() || file.fileSize()) return false;
    total = size;
    return true;
  }
  template<class File, class Update>
  bool write(File& file, const uint8_t* data, uint16_t count, Update update) {
    if (!total) { file.write(data, count); return true; }
    if ((count != 512 && count != 1024) || bytes > total ||
        count > total - bytes || file.curPosition() != bytes ||
        file.write(data, count) != count) return false;
    for (uint16_t offset = 0; offset < count; offset += 512) {
      uint16_t part = 0;
      accept(update(data + offset, raw, part));
      sum += part;
    }
    return true;
  }
};

struct SdFastCrcCandidate {
  uint32_t raw;
  uint16_t sum;
};
