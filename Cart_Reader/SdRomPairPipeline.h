// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SdFastCrcFused.h"

// Reuse the actual cartridge read routine; never change mapper state from
// an SPI callback. Addresses are bytes, including MD's word-address bus.
enum SdRomPairSum : uint8_t { SD_PAIR_NONE, SD_PAIR_BYTES, SD_PAIR_BE16 };
typedef void (*SdRomReadPair)(uint32_t, uint8_t*);

template<class Bus, class ReadPair, class CrcByte>
static inline void sdRomSendPair512(const uint8_t* src, uint8_t* dst,
    uint32_t address, SdFastCrcCandidate& candidate, SdRomPairSum mode,
    Bus& bus, ReadPair readPair, CrcByte crcByte) {
  uint32_t raw = candidate.raw;
  uint16_t sum = 0;
  uint8_t remaining = 0;
  do {
    const uint8_t hi = *src++, lo = *src++;
    bus.start(hi);
    readPair(address, dst);
    raw = crcByte(raw, hi);
    bus.wait();
    bus.start(lo);
    raw = crcByte(raw, lo);
    if (mode == SD_PAIR_BYTES) sum += uint16_t(hi) + lo;
    else if (mode == SD_PAIR_BE16) sum += (uint16_t(hi) << 8) | lo;
    bus.wait();
    dst += 2;
    address += 2;
  } while (--remaining);
  bus.end();
  candidate.raw = raw;
  candidate.sum = sum;
}

// Stack-local ping-pong bookkeeping. A speculative result is committed
// only for an exact 512-byte write with exactly one driver callback.
struct SdRomPairPipeline {
  uint8_t* extra = nullptr;
  uint8_t* data = nullptr;
#if !defined(OPTION_VERBOSE_PROFILE) || OPTION_VERBOSE_PROFILE
  uint32_t fused = 0, misses = 0;
#endif
  bool ready = false;
  void resetBank(uint8_t* base) { data = base; ready = false; }

  template<class File, class Arm, class Finish, class Update>
  bool write(File& file, SdRomFastStream& stream, uint8_t* base,
      uint32_t nextAddress, bool more, SdRomPairSum mode,
      Arm arm, Finish finish, Update update) {
    // Keep the original size/alignment/position checks, sharing one
    // remaining-length calculation between validation and prefetch arming.
    if (!extra || !data || stream.bytes > stream.total || (stream.total & 511UL))
      return false;
    const uint32_t remaining = stream.total - stream.bytes;
    if (remaining < 512 || file.curPosition() != stream.bytes) return false;
    SdFastCrcCandidate candidate{stream.raw, 0};
    uint8_t* next = data == base ? extra : base;
    const bool armed = more && !(nextAddress & 511UL) && remaining > 512;
    if (armed) arm(data, next, nextAddress, candidate);
    const size_t written = file.write(data, 512);
    ready = armed && finish(written);
    if (written != 512) return false;
    if (ready) {
#if !defined(OPTION_VERBOSE_PROFILE) || OPTION_VERBOSE_PROFILE
      ++fused;
#endif
    } else {
#if !defined(OPTION_VERBOSE_PROFILE) || OPTION_VERBOSE_PROFILE
      if (armed) ++misses;
#endif
      candidate.raw = update(data, stream.raw, candidate.sum, mode);
    }
    // Mega Drive's internal checksum omits the first 512-byte header.
    if (mode != SD_PAIR_BE16 || stream.bytes != 0) stream.sum += candidate.sum;
    stream.accept(candidate.raw);
    if (ready) data = next;
    return true;
  }
};
