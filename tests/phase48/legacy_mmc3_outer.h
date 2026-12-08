// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
// Reference: exact phase47 MMC3 outer-control bodies, with wrapper calls expanded.
template<class W> static void legacyPrgOuter(uint16_t mapper, uint16_t i, uint16_t banks, W write) {
  auto mmc3Pair = [&](uint8_t a,uint8_t b){write(0x8000,a);write(0x8001,b);};
  auto outerPair = [&](uint8_t a,uint8_t b){write(0x5000,a);write(0x5001,b);write(0x6000,a);write(0x6001,b);};
  if (mapper == 37) {
    if (i == 0) {
      write(0x6000, 0);
    } else if (i == 8) {
      write(0x6000, 3);
    } else if (i == 16) {
      write(0x6000, 4);
    }
  }
  if (mapper == 44) {
    write(0xA001, 0x80 | ((i >> 4) & 0x07));
  }
  if (mapper == 47) {
    write(0x6000 + (i >> 4), 0);
  }
  if (mapper == 49) {
    write(0x6000, ((i & 0x30) << 2) | 1);
  }
  if (mapper == 52) {
    write(0x6000, (i & 0x70) >> 4);
  }
  if ((mapper == 115) || (mapper == 248)) {
    write(0x6000, (i & 0x20) << 1);
  }
  if (mapper == 116) {
    write(0x4100, 0x01);
  }
  if ((mapper == 126) || (mapper == 422) || (mapper == 534)) {
    write(0x6800, (i & 0x300) >> 4 | (i & 0x70) >> 4);
  }
  if (mapper == 134) {
    write(0x6000, (i & 0x40) >> 2);
    write(0x6001, (i & 0x30) >> 4);
  }
  if (mapper == 176) {
    write(0x5FF1, (i & 0xE0) >> 1);
  }
  if (mapper == 245) {
    if (i == 0) {
      mmc3Pair(0, 0);
    }
    if (i == 64) {
      mmc3Pair(0, 0xFF);
    }
  }
  if ((mapper == 224) || (mapper == 268)) {
    outerPair(((i & 0x70) >> 4) | ((i & 0xC00) >> 6), ((i & 0x80) >> 3) | ((i & 0x300) >> 6) | 0x60);
  }
  if (mapper == 315) {
    write(0x6800, (i & 30) >> 3);
  }
  if (mapper == 351) {
    write(0x5001, i << 1);
  }
  if (mapper == 366) {
    write(0x6800 + (i & 0x70), i);
  }
  if (mapper == 995) {
    outerPair(((i & 0x70) >> 4) | ((i & 0xC00) >> 6), ((i & 0x80) >> 4) | ((i & 0x100) >> 6) | ((i & 0x200) >> 8) | 0x60);
  }
  if (mapper == 996) {
    outerPair(((i & 0x70) >> 4) | ((i & 0x180) >> 3), 0x60);
  }
  if (mapper == 997) {
    if (i >= banks / 2) {
      write(0x5000, ((i & 0x70) >> 4) | ((i & 0xC00) >> 6) | 0x88);
      write(0x6000, ((i & 0x70) >> 4) | ((i & 0xC00) >> 6) | 0x88);
    } else {
      write(0x5000, ((i & 0x70) >> 4) | ((i & 0xC00) >> 6));
      write(0x6000, ((i & 0x70) >> 4) | ((i & 0xC00) >> 6));
    }
    write(0x6001, ((i & 0x80) >> 3) | ((i & 0x300) >> 6) | 0x60);
    write(0x6002, 0x00);
    write(0x6003, 0x00);
  }
  if ((mapper == 998) || (mapper == 999)) {
    outerPair(((i & 0x70) >> 4), 0x60);
  }
  if ((mapper == 224) || (mapper == 268) || (mapper == 995) || (mapper == 996) || (mapper == 997) || (mapper == 998) || (mapper == 999)) {
    write(0x5002, 0x00);
    write(0x5003, 0x00);
    write(0x6002, 0x00);
    write(0x6003, 0x00);
  }
}
template<class W> static void legacyChrOuter(uint16_t mapper, uint16_t i, W write) {
  if (mapper == 12) {
    write(0x4132, (i & 0x100) >> 8 | (i & 0x100) >> 4);
  }
  if (mapper == 37) {
    if (i == 0) {
      write(0x6000, 0);
    } else if (i == 64) {
      write(0x6000, 3);
    } else if (i == 128) {
      write(0x6000, 4);
    }
  }
  if (mapper == 44) {
    write(0xA001, 0x80 | ((i >> 7) & 0x07));
  }
  if (mapper == 47) {
    write(0x6800 + ((i & 0x180) >> 7), 0);
  }
  if (mapper == 49) {
    write(0x6800, ((i & 0x180) >> 1) | 1);
  }
  if (mapper == 52) {
    write(0x6000, (i & 0x180) >> 3 | (i & 0x200) >> 7);
  }
  if ((mapper == 115) || (mapper == 248)) {
    write(0x6001, (i & 0x100) >> 8);
  }
  if (mapper == 116) {
    write(0x4100, 0x01 | ((i & 0x100) >> 6));
  }
  if (mapper == 126) {
    write(0x6800, (i & 0x200) >> 5 | (i & 0x100) >> 3);
  }
  if (mapper == 134) {
    write(0x6000, (i & 0x200) >> 4);
    write(0x6001, (i & 0x180) >> 3);
  }
  if (mapper == 176) {
    write(0x5FF2, (i & 0x700) >> 3);
  }
  if ((mapper == 224) || (mapper == 268) || (mapper == 995) || (mapper == 996) || (mapper == 997)) {
    write(0x5000, ((i & 0x380) >> 4) | ((i & 0xC00) >> 9));
    write(0x6000, ((i & 0x380) >> 4) | ((i & 0xC00) >> 9));
  }
  if (mapper == 315) {
    write(0x6800, ((i & 0x100) >> 8) | ((i & 0x80) >> 6) | ((i & 0x40) >> 3));
  }
  if (mapper == 351) {
    write(0x5000, (i >> 1) & 0xFC);
  }
  if (mapper == 366) {
    write(0x6800 + ((i & 0x380) >> 3), i);
  }
  if ((mapper == 422) || (mapper == 534)) {
    write(0x6800, (i & 0x380) >> 4);
  }
  if ((mapper == 998) || (mapper == 999)) {
    write(0x5000, (i & 0x80) >> 4);
    write(0x6000, (i & 0x80) >> 4);
  }
}
