// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/PceWsRomFast.h"
#include <cassert>
#include <cstdio>

int main() {
  for (unsigned n = 0; n < 256; ++n) {
    unsigned expected = 0;
    for (unsigned bit = 0; bit < 8; ++bit)
      expected |= ((n >> bit) & 1u) << (7 - bit);
    assert(pceRomReverseBits(n) == expected);
    assert(pceRomReverseBits(pceRomReverseBits(n)) == n);
  }
  // All supported power-of-two WonderSwan sizes, ordinary and Witch.
  for (uint32_t size = 262144UL; size <= 16777216UL; size *= 2) {
    for (unsigned witch = 0; witch < 2; ++witch) {
      uint32_t count = 0;
      uint16_t legacy = 0, combined = 0, excluded = 0;
      uint32_t progress = 0;
      for (uint16_t bank = 256 - (size >> 16); bank < 256; ++bank) {
        for (unsigned off = 0; off < 128; ++off, progress += 512) {
          const uint16_t n = wsRomChecksumCount(witch, bank, progress, size);
          const uint16_t reference = witch && bank < 254 ? 0 :
              (progress == size - 512 ? 510 : 512);
          assert(n == reference);
          count += n;
          // Exercise wraparound and the final-sector subtraction.
          for (unsigned i = 0; i < 512; ++i) {
            const uint8_t v = (bank * 13u + off * 7u + i * 3u) & 255u;
            if (i < reference) legacy += v;
            if (n) combined += v;
            if (n == 510 && i >= 510) excluded += v;
          }
        }
      }
      assert(count == (witch ? 131072UL : size) - 2);
      assert(uint16_t(combined - excluded) == legacy);
    }
  }
  puts("PCE bit reversal and WS checksum boundary tests passed");
}
