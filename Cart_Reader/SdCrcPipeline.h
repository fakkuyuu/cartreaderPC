// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t* dst, uint32_t crc,
                                          const uint32_t* table);
#if defined(__AVR_ATmega2560__) && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
#include "SdCrcAlignedTable.h"
#define SD_CRC_ALIGNED_CORE 1
extern "C" uint32_t sdSpiReceiveCrc512AlignedAvr(uint8_t* dst, uint32_t crc,
                                                 const uint32_t* table);
#else
#define SD_CRC_ALIGNED_CORE 0
#endif

// One candidate per file.read call. Only a direct 512 B transfer into the
// exact caller buffer qualifies. Metadata/cache buffers are never folded
// into the file CRC. Commit only after the file API returns all 512 bytes.
class SdCrcPipeline {
  const uint32_t* table = nullptr;
  uint8_t* target = nullptr;
  uint32_t digest = 0;
  uint32_t accepted = 0;
  uint8_t hits = 0;
#if SD_CRC_ALIGNED_CORE
  uint32_t alignedAccepted = 0;
  bool candidateAligned = false;
  uint8_t firstSpi = 255;
#endif
 public:
  void begin(const uint32_t* ramTable) {
    table = ramTable; target = nullptr; hits = 0; accepted = 0;
#if SD_CRC_ALIGNED_CORE
    alignedAccepted = 0; candidateAligned = false; firstSpi = 255;
#endif
  }
  void prepare(uint8_t* dst, size_t count, uint32_t crc) {
    target = table && count == 512 ? dst : nullptr;
    digest = crc; hits = 0;
  }
  bool receive(uint8_t* dst, size_t count) {
    if (!target || dst != target || count != 512) return false;
    if (hits) { hits = 2; return false; }  // ambiguous: fall back to final buffer
#if SD_CRC_ALIGNED_CORE
    // Capture the divider during the first exact candidate, not after SPI restore.
    // Bits 0..1 = SPR1:SPR0; bit 2 = SPI2X. Code 4 is F_CPU/2.
    const uint8_t spi = (SPCR & (_BV(SPR0) | _BV(SPR1))) |
                        ((SPSR & _BV(SPI2X)) ? 4 : 0);
    if (firstSpi == 255) firstSpi = spi;
    candidateAligned = sdCrcCanUseAligned(table, spi == 4);
    if (candidateAligned) digest = sdSpiReceiveCrc512AlignedAvr(dst, digest, table);
    else
#endif
      digest = sdSpiReceiveCrc512Avr(dst, digest, table);
    hits = 1;
    return true;
  }
  bool take(const uint8_t* data, size_t count, uint32_t& crc) {
    const bool valid = target && data == target && count == 512 && hits == 1;
    target = nullptr; hits = 0;
    if (!valid) return false;
    crc = digest; ++accepted;
#if SD_CRC_ALIGNED_CORE
    if (candidateAligned) ++alignedAccepted;
#endif
    return true;
  }
  uint32_t end(uint32_t* aligned = nullptr, uint8_t* spi = nullptr) {
    if (aligned) {
#if SD_CRC_ALIGNED_CORE
      *aligned = alignedAccepted;
#else
      *aligned = 0;
#endif
    }
    if (spi) {
#if SD_CRC_ALIGNED_CORE
      *spi = firstSpi;
#else
      *spi = 255;
#endif
    }
    table = nullptr; target = nullptr; hits = 0;
    return accepted;
  }
};
#undef SD_CRC_ALIGNED_CORE
