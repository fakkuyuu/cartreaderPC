// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdWritePrefetch.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static unsigned calls;
static uint32_t lastAddress;
static uint8_t expected[512];
static void mockPrefetch(const uint8_t* src, uint8_t* dst, uint32_t address) {
  assert(src != dst);
  ++calls; lastAddress = address;
  memcpy(dst, expected, 512);
}
struct Bus {
  const uint8_t* source;
  const uint8_t* next;
  uint32_t address;
  unsigned tx = 0, rx = 0, waits = 0, delays = 0;
  bool active = false, pending = false;
  Bus(const uint8_t* s, const uint8_t* n, uint32_t a) : source(s), next(n), address(a) {}
  void begin(uint32_t a) { assert(!active && a == address && !(a & 511)); active = true; }
  void start(uint8_t b) { assert(active && !pending && tx < 512 && b == source[tx]); ++tx; pending = true; }
  uint16_t readWord() {
    assert(active && pending && tx == 2 * rx + 1 && rx < 256);
    const unsigned i = 2 * rx++;
    return uint16_t(next[i]) | (uint16_t(next[i+1]) << 8);
  }
  void highDelay() { assert(active && pending && tx == 2 * rx); ++delays; }
  void wait() { assert(active && pending); pending = false; ++waits; }
  void end() { assert(active && !pending && tx == 512 && rx == 256 && waits == 512 && delays == 256); active = false; }
};
int main() {
  unsigned cases = 0;
  uint8_t src[514], dst[514], other[514], original[514];
  for (unsigned seed=0; seed<128; ++seed) {
    for (unsigned i=0; i<514; ++i) src[i] = uint8_t(seed * 13 + i * 37 + i/7);
    for (unsigned i=0; i<512; ++i) expected[i] = uint8_t(seed * 31 + i * 17 + i/11);
    memcpy(original, src, sizeof(src)); memset(dst, 0xa5, sizeof(dst));
    const uint32_t address = seed * 0x20000UL + 0x1fe00UL;
    Bus bus(src+1, expected, address);
    gbaSdWriteBurst512(src+1, dst+1, address, bus);
    assert(!bus.active && !memcmp(src, original, sizeof(src)));
    assert(dst[0]==0xa5 && dst[513]==0xa5 && !memcmp(dst+1, expected, 512));
    ++cases;
    for (unsigned mode=0; mode<10; ++mode) {
      SdWritePrefetch p; calls = 0; memset(dst, 0xa5, sizeof(dst));
      p.arm(src+1, mode==6 ? src+1 : dst+1, mode==7 ? address+2 : address,
            mode==8 ? nullptr : mockPrefetch);
      assert(!p.send(other+1, 512));
      assert(!p.send(src+1, 511));
      if (mode==9) p.clear();
      const bool eligible = mode<6 && mode!=5;
      if (mode!=5) assert(p.send(src+1, 512)==eligible);
      if (eligible) {
        assert(calls==1 && lastAddress==address && !memcmp(dst+1, expected, 512));
        if (mode==1) assert(!p.send(src+1, 512));
        if (mode==4) p.clear();
      } else assert(calls==0);
      assert(p.finish(mode==2 ? 511 : mode==3 ? 0 : 512)==(mode==0));
      assert(!p.send(src+1, 512) && !p.finish(512));
      assert(dst[0]==0xa5 && dst[513]==0xa5 && !memcmp(src, original, sizeof(src)));
      ++cases;
    }
  }
  std::printf("PASS: %u SPI/prefetch scope and burst model cases\n", cases);
}
