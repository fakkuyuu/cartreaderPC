// SPDX-License-Identifier: GPL-3.0-or-later
#include "GbaSdSeqIndexedProbe.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

int main() {
  uint8_t source[512], data[512];
  unsigned cases = 0;
  for (unsigned seed=0; seed<16; ++seed) {
    for (unsigned i=0; i<512; ++i) source[i]=uint8_t(i*37+i/7+seed*31);
    memcpy(data,source,512);
    for (bool full : {false,true}) {
      unsigned calls=0;
      const unsigned sample[]={0,63,127,191,255};
      auto read=[&](uint8_t word)->uint16_t {
        assert(calls < (full ? 256U : 5U));
        assert(word == (full ? calls : sample[calls]));
        ++calls;
        return uint16_t(source[2U*word]) | (uint16_t(source[2U*word+1])<<8);
      };
      assert(gbaSdSeqVerifyIndexed(data,full,read));
      assert(calls==(full ? 256U : 5U));
      ++cases;
      for (unsigned byte=0; byte<512; ++byte) {
        const unsigned word=byte/2;
        const bool checked=full || word==0 || word==63 || word==127 || word==191 || word==255;
        data[byte]^=1; calls=0;
        assert(gbaSdSeqVerifyIndexed(data,full,read)==!checked);
        data[byte]^=1; ++cases;
      }
    }
  }
  std::printf("PASS: %u indexed probe order/corruption cases\n", cases);
}
