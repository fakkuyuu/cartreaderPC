// SPDX-License-Identifier: GPL-3.0-or-later
#include "GbaSdSeqProbe.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main() {
  uint8_t reference[512], burst[512];
  for (unsigned i = 0; i < sizeof(reference); ++i)
    reference[i] = uint8_t(i * 37 + i / 7);
  memcpy(burst, reference, sizeof(burst));
  unsigned cases = 0;
  for (uint32_t address = 0; address < 0x2000000UL; address += 512) {
    const uint32_t within = address % 131072UL;
    assert(gbaSdSeqFullProbe(address) == (address < 2048UL || within == 0 || within == 130560UL));
    assert(within + 512 <= 131072UL);
    ++cases;
  }
  const uint32_t address = 0x1fffe00UL;
  unsigned calls = 0;
  auto read = [&](uint32_t a) -> uint16_t {
    assert(a >= address && a - address < 512 && !(a & 1));
    ++calls;
    const unsigned i = a - address;
    return uint16_t(reference[i]) | (uint16_t(reference[i + 1]) << 8);
  };
  assert(gbaSdSeqVerify(burst, address, true, read) && calls == 256);
  calls = 0;
  assert(gbaSdSeqVerify(burst, address, false, read) && calls == 5);
  calls = 0;
  assert(!gbaSdSeqVerify(burst, address + 2, false, read) && calls == 0);
  cases += 3;
  for (unsigned i = 0; i < 512; ++i) {
    burst[i] ^= 1;
    assert(!gbaSdSeqVerify(burst, address, true, read));
    const unsigned w = i & ~1U;
    const bool sampled = w == 0 || w == 126 || w == 254 || w == 382 || w == 510;
    assert(gbaSdSeqVerify(burst, address, false, read) != sampled);
    burst[i] ^= 1;
    cases += 2;
  }
  std::printf("GBA SD sequential probe: %u cases passed\n", cases);
}
