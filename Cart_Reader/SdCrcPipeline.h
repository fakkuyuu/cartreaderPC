// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t* dst, uint32_t crc,
                                          const uint32_t* table);

// One candidate per file.read call. Only a direct 512 B transfer into the
// exact caller buffer qualifies. Metadata/cache buffers are never folded
// into the file CRC. Commit only after the file API returns all 512 bytes.
class SdCrcPipeline {
  const uint32_t* table = nullptr;
  uint8_t* target = nullptr;
  uint32_t digest = 0;
  uint32_t accepted = 0;
  uint8_t hits = 0;
 public:
  void begin(const uint32_t* ramTable) {
    table = ramTable; target = nullptr; hits = 0; accepted = 0;
  }
  void prepare(uint8_t* dst, size_t count, uint32_t crc) {
    target = table && count == 512 ? dst : nullptr;
    digest = crc; hits = 0;
  }
  bool receive(uint8_t* dst, size_t count) {
    if (!target || dst != target || count != 512) return false;
    if (hits) { hits = 2; return false; }  // ambiguous: fall back to final buffer
    digest = sdSpiReceiveCrc512Avr(dst, digest, table);
    hits = 1;
    return true;
  }
  bool take(const uint8_t* data, size_t count, uint32_t& crc) {
    const bool valid = target && data == target && count == 512 && hits == 1;
    target = nullptr; hits = 0;
    if (!valid) return false;
    crc = digest; ++accepted;
    return true;
  }
  uint32_t end() {
    table = nullptr; target = nullptr; hits = 0;
    return accepted;
  }
};
