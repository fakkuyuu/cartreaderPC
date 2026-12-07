// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

#if defined(__AVR__) && defined(__AVR_HAVE_MUL__) && OPTION_SD_CRC32_AVR_ASM
extern "C" uint32_t sdCrc32RamGroups(const uint8_t* data, uint16_t groups,
                                      uint32_t crc, const uint32_t* table);
#endif

// Reflected IEEE CRC32, existing interleaved 256 x uint32_t RAM table.
// Input/output are the uncomplemented running CRC, like updateCRC.
static inline uint32_t sdCrc32RamUpdate(const uint8_t* data, size_t length,
                                        uint32_t crc, const uint32_t* table) {
#if defined(__AVR__) && defined(__AVR_HAVE_MUL__) && OPTION_SD_CRC32_AVR_ASM
  const uint16_t groups = length >> 2;
  if (groups) {
    crc = sdCrc32RamGroups(data, groups, crc, table);
    data += size_t(groups) * 4;
    length &= 3;
  }
#endif
  while (length--) crc = (crc >> 8) ^ table[uint8_t(crc) ^ *data++];
  return crc;
}
