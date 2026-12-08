// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Existing GBA-mode refusal chain. Mode 32 has a different handshake and
// mode 36 is reserved. PCE uses the same frames but skips digest-query mode 33.
static inline uint8_t pcNextGbaRetryMode(uint8_t mode, bool allowDigestQuery) {
  switch (mode) {
    case 39: return 38;
    case 38: return 37;
    case 37: return 35;
    case 35: return 34;
    case 34: return allowDigestQuery ? 33 : 31;
    case 33: return 31;
    default: return mode > 16 ? mode - 1 : 0;
  }
}

// Callers negotiate only 128, 256, 512 or 1024 bytes.
static inline uint8_t pcRetryWordsPerChunk(uint16_t frameSize) {
  return uint8_t((frameSize < 512 ? frameSize : 512) / 2);
}
static inline uint8_t pcRetryChunkCount(uint16_t frameSize) {
  return frameSize == 1024 ? 2 : 1;
}

// Preserve the old chunk boundaries, callbacks and byte order. An 8-bit
// zero counter represents 256 words; CRC and UART policy belong to emit.
template<class Begin, class Read, class Emit>
static inline void pcLegacyRetryPayload(uint32_t block, uint16_t frameSize,
                                       Begin begin, Read read, Emit emit) {
  uint32_t address = block * frameSize;
  uint8_t chunks = pcRetryChunkCount(frameSize);
  do {
    begin(address);
    uint8_t wordsLeft = pcRetryWordsPerChunk(frameSize);
    do {
      uint8_t word[2];
      read(word);
      emit(word[0]);
      emit(word[1]);
    } while (--wordsLeft);
    address += 512;
  } while (--chunks);
}
