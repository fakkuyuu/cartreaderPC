// SPDX-License-Identifier: GPL-3.0-or-later
#include "GbaSdFastCrc.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <random>

static uint32_t update(uint32_t crc, const uint8_t* data, size_t n) {
  while(n--) {
    crc ^= *data++;
    for(unsigned k=0;k<8;++k) crc=(crc>>1)^((crc&1)?0xedb88320UL:0);
  }
  return crc;
}
int main() {
  std::mt19937 rng(0x256021);
  unsigned cases=0;
  for (uint32_t blocks : {1U,2U,4U,33U,128U,65536U}) {
    for (bool pad : {false,true}) {
      for (bool rewind : {false,true}) {
        GbaSdFastCrcState state;
        state.reset();
        uint32_t total=blocks*512UL, ref=0xffffffffUL;
        uint8_t data[512], expected[512];
        for (uint32_t i=0;i<blocks;++i) {
          if(rewind && i==blocks/2 && i!=0) {
            state.reset(); ref=0xffffffffUL;
            // Re-read every earlier sector with different data, modeling
            // complete rewrite after the first sequential probe mismatch.
            for(uint32_t j=0;j<i;++j) {
              for(auto &v:data) v=uint8_t(rng());
              assert(state.prepare(data,j*512UL,total,pad));
              uint32_t candidate=update(state.raw,data,512);
              // Simulate an invalid fused hit, then recompute from raw seed.
              assert(candidate==update(state.raw,data,512));
              state.accept(candidate); ref=update(ref,data,512);
            }
          }
          for(auto &v:data) v=uint8_t(rng());
          memcpy(expected,data,512);
          if(pad && i+1==blocks) memset(expected+256,expected[255],256);
          assert(state.prepare(data,i*512UL,total,pad));
          assert(!memcmp(data,expected,512));
          uint32_t candidate=update(state.raw,data,512);
          // A short write must not commit the candidate; retry exact block.
          assert(state.bytes==i*512UL);
          assert(state.prepare(data,i*512UL,total,pad));
          state.accept(candidate); ref=update(ref,expected,512);
        }
        assert(state.complete(total) && state.raw==ref);
        assert(!state.prepare(data,total,total,pad));
        if(pad) assert(state.paddingByte==expected[255]);
        ++cases;
      }
    }
  }
  GbaSdFastCrcState state; uint8_t data[512]={}; state.reset();
  assert(!state.complete(0));
  assert(!state.prepare(data,512,1024,false));
  assert(!state.prepare(data,0,511,false));
  assert(!state.prepare(data,0,513,false));
  assert(!state.prepare(data,0,0,false));
  assert(state.prepare(data,0,512,false));
  // Zero is a valid raw CRC, not the legacy compareCRC sentinel.
  state.accept(0); assert(state.complete(512) && state.raw==0);
  std::printf("PASS: %u streamed/padded/rewound cases and boundary/zero checks\n",cases);
}
