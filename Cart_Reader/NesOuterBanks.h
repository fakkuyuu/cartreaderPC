// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Shared MMC3-family outer-bank control. Called once per bank, never in
// the per-byte or per-sector read loop. Keep the order of every bus write,
// including the deliberately repeated 6002/6003 writes for mapper 997.
template<class Write>
static inline void nesMmc3OuterBank(bool chr, uint16_t mapper, uint16_t i,
                                    uint16_t banks, Write write) {
  switch (mapper) {
    case 12:
      if (chr) write(0x4132, (i & 0x100) >> 8 | (i & 0x100) >> 4);
      break;
    case 37:
      if (i == 0) write(0x6000, 0);
      else if (i == (chr ? 64 : 8)) write(0x6000, 3);
      else if (i == (chr ? 128 : 16)) write(0x6000, 4);
      break;
    case 44:
      write(0xA001, 0x80 | ((chr ? i >> 7 : i >> 4) & 7));
      break;
    case 47:
      write(chr ? uint16_t(0x6800 + ((i & 0x180) >> 7)) : uint16_t(0x6000 + (i >> 4)), 0);
      break;
    case 49:
      write(chr ? 0x6800 : 0x6000, (chr ? (i & 0x180) >> 1 : (i & 0x30) << 2) | 1);
      break;
    case 52:
      write(0x6000, chr ? ((i & 0x180) >> 3 | (i & 0x200) >> 7) : (i & 0x70) >> 4);
      break;
    case 115: case 248:
      write(chr ? 0x6001 : 0x6000, chr ? (i & 0x100) >> 8 : (i & 0x20) << 1);
      break;
    case 116:
      write(0x4100, 1 | (chr ? (i & 0x100) >> 6 : 0));
      break;
    case 126: case 422: case 534:
      write(0x6800, chr ? (mapper == 126 ? ((i & 0x200) >> 5 | (i & 0x100) >> 3) : (i & 0x380) >> 4)
                         : ((i & 0x300) >> 4 | (i & 0x70) >> 4));
      break;
    case 134:
      write(0x6000, chr ? (i & 0x200) >> 4 : (i & 0x40) >> 2);
      write(0x6001, chr ? (i & 0x180) >> 3 : (i & 0x30) >> 4);
      break;
    case 176:
      write(chr ? 0x5FF2 : 0x5FF1, chr ? (i & 0x700) >> 3 : (i & 0xE0) >> 1);
      break;
    case 245:
      if (!chr && (i == 0 || i == 64)) {
        write(0x8000, 0);
        write(0x8001, i == 64 ? 0xff : 0);
      }
      break;
    case 315:
      write(0x6800, chr ? (((i & 0x100) >> 8) | ((i & 0x80) >> 6) | ((i & 0x40) >> 3)) : (i & 30) >> 3);
      break;
    case 351:
      write(chr ? 0x5000 : 0x5001, chr ? (i >> 1) & 0xFC : i << 1);
      break;
    case 366:
      write(0x6800 + (chr ? (i & 0x380) >> 3 : i & 0x70), i);
      break;
    case 224: case 268: case 995: case 996: case 997: case 998: case 999: {
      const uint8_t low = (i & 0x70) >> 4;
      const uint8_t common = low | ((i & 0xC00) >> 6);
      if (chr) {
        const uint8_t a = mapper >= 998 ? (i & 0x80) >> 4 : ((i & 0x380) >> 4) | ((i & 0xC00) >> 9);
        write(0x5000, a);
        write(0x6000, a);
        break;
      }
      const uint8_t normalB = ((i & 0x80) >> 3) | ((i & 0x300) >> 6) | 0x60;
      if (mapper == 997) {
        const uint8_t a = common | (i >= banks / 2 ? 0x88 : 0);
        write(0x5000, a);
        write(0x6000, a);
        write(0x6001, normalB);
        write(0x6002, 0);
        write(0x6003, 0);
      } else {
        uint8_t a = common, b = normalB;
        if (mapper == 995)
          b = ((i & 0x80) >> 4) | ((i & 0x100) >> 6) | ((i & 0x200) >> 8) | 0x60;
        else if (mapper == 996) { a = low | ((i & 0x180) >> 3); b = 0x60; }
        else if (mapper >= 998) { a = low; b = 0x60; }
        write(0x5000, a);
        write(0x5001, b);
        write(0x6000, a);
        write(0x6001, b);
      }
      write(0x5002, 0);
      write(0x5003, 0);
      write(0x6002, 0);
      write(0x6003, 0);
      break;
    }
  }
}

// Bus conflict selection deliberately retains the original sticky flag:
// after any matching read, later misses do not use the fallback write.
// Compare the full 16-bit bank value before truncating the written byte.
template<class Read, class Write, class Dump>
static inline void nesBusConflictBanks(uint16_t count, uint16_t scanBase,
    uint16_t scanSize, uint16_t fallbackBase, uint8_t shift,
    Read read, Write write, Dump dump) {
  bool busConflict = true;
  for (uint16_t i = 0; i < count; ++i) {
    const uint16_t value = uint16_t(i << shift);
    for (uint16_t x = 0; x < scanSize; ++x) {
      const uint16_t address = uint16_t(scanBase + x);
      if (read(address) == value) {
        write(address, uint8_t(value));
        busConflict = false;
        break;
      }
    }
    if (busConflict) write(uint16_t(fallbackBase + i), uint8_t(value));
    dump();
  }
}
