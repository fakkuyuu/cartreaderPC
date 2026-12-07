// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

#if defined(__AVR_ATmega2560__)
// The caller latches the aligned cartridge address and owns both buffers.
extern "C" void gbaSdWriteBurst512Avr(const uint8_t* src, uint8_t* dst);
extern "C" void gbaSdWriteBurst512AvrFast(const uint8_t* src, uint8_t* dst);
extern "C" uint8_t gbaSdWriteBurst512AvrScheduled(const uint8_t* src, uint8_t* dst);
#endif

// One candidate per file.write call. Only an exact direct 512-byte data
// send may perform cartridge prefetch; metadata and cached sends must not.
typedef void (*SdWritePrefetchFn)(const uint8_t*, uint8_t*, uint32_t);
class SdWritePrefetch {
  const uint8_t* source = nullptr;
  uint8_t* target = nullptr;
  uint32_t address = 0;
  SdWritePrefetchFn run = nullptr;
  uint8_t hits = 0;
 public:
  void clear() { source = nullptr; target = nullptr; run = nullptr; hits = 0; }
  void arm(const uint8_t* src, uint8_t* dst, uint32_t next, SdWritePrefetchFn fn) {
    clear();
    if (!src || !dst || src == dst || !fn || (next & 511UL)) return;
    source = src; target = dst; address = next; run = fn;
  }
  bool send(const uint8_t* src, size_t count) {
    if (!source || source != src || count != 512) return false;
    if (hits) { hits = 2; return false; }
    run(source, target, address);
    hits = 1;
    return true;
  }
  bool finish(size_t written) {
    const bool valid = source && hits == 1 && written == 512;
    clear();
    return valid;
  }
};

// Send the current block without modifying it; read the next block into
// separate storage. Bus.wait completes the outstanding byte before SPDR
// is written again. The RD high delay belongs inside the second SPI byte.
template<class Bus>
static inline void gbaSdWriteBurst512(const uint8_t* src, uint8_t* dst,
                                     uint32_t address, Bus& bus) {
  bus.begin(address);
  uint8_t remaining = 0;
  do {
    bus.start(*src++);
    const uint16_t word = bus.readWord();
    bus.wait();
    bus.start(*src++);
    *dst++ = uint8_t(word);
    *dst++ = uint8_t(word >> 8);
    bus.highDelay();
    bus.wait();
  } while (--remaining);
  bus.end();
}
