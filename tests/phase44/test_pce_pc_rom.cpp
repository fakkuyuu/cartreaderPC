// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/PcePcRom.h"
#include "../../Cart_Reader/PcRetrySpan.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>

static PcePcRomLocation expected(uint16_t size, uint32_t offset) {
  if (size == 384 && offset >= 256UL*1024)
    return {uint32_t(512UL*1024 + offset - 256UL*1024), 255};
  if (size == 2560) {
    for (uint8_t bank = 0; bank < 4; ++bank) {
      const uint32_t start = uint32_t(bank + 1) * 512 * 1024;
      if (offset >= start && offset < start + 512UL*1024)
        return {uint32_t(512UL*1024 + offset - start), bank};
    }
  }
  return {offset, 255};
}

int main() {
  std::mt19937 rng(44);
  unsigned long frames = 0;
  for (uint16_t size : {16,32,128,256,384,512,768,1024,2560}) {
    assert(pcePcRomSizeSupported(size));
    for (uint16_t frame : {128,256,512,1024}) {
      std::vector<uint32_t> order;
      for (uint32_t offset=0; offset < uint32_t(size)*1024; offset+=frame)
        order.push_back(offset);
      std::shuffle(order.begin(), order.end(), rng);
      for (uint32_t offset : order) {
        uint32_t bus=0, emitted=0;
        uint8_t bank=255;
        pcLegacyRetryPayload(offset/frame, frame, [&](uint32_t chunk) {
          const auto m=pcePcRomLocation(size,chunk);
          bus=m.address; bank=m.bank;
        }, [&](uint8_t* word) {
          for (uint8_t i=0;i<2;++i) {
            auto ref=expected(size,offset+emitted+i);
            assert(bus==ref.address && bank==ref.bank);
            word[i]=uint8_t(bus++ ^ bank);
          }
        }, [&](uint8_t value) {
          auto ref=expected(size,offset+emitted++);
          assert(value==uint8_t(ref.address ^ ref.bank));
        });
        assert(emitted==frame);
        ++frames;
      }
    }
  }
  assert(!pcePcRomSizeSupported(0) && !pcePcRomSizeSupported(2048));
  std::printf("PCE PC mapping: %lu shuffled frames passed\n",frames);
}
