// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// The caller has already consumed the four magic bytes. Preserve the
// original six timed reads and CRC coverage, including invalid headers.
// No payload access, allocation, deadline change or failure recovery here.
template<class Read, class Crc>
static inline bool pcReadTimedReplyHeader(uint8_t op, uint16_t seq,
    uint16_t& length, uint16_t& check, Read read, Crc crc) {
  uint8_t header[6];
  check = 0xffff;
  for (uint8_t i = 0; i < sizeof(header); ++i) {
    if (!read(header[i])) return false;
    check = crc(check, header[i]);
  }
  length = header[4] | (uint16_t(header[5]) << 8);
  return header[0] == 1 && header[1] == (op | 0x80) &&
      header[2] == uint8_t(seq) && header[3] == uint8_t(seq >> 8);
}
