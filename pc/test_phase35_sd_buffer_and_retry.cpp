// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdPcBufferLoan.h"
#include "PcRetrySpan.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <stdint.h>
#include <initializer_list>

int main() {
  uint8_t control[SdPcBufferLoan::capacity+2], other[512];
  unsigned loanCases=0, frameCases=0, mdCases=0;
  for (unsigned flags=0; flags<16; ++flags) {
    for (int gap : {0,1279,1280,1794,2305,2306,4096}) {
      SdPcBufferLoan loan;
      memset(control,0xa5,sizeof(control));
      uint8_t* data=(flags&1)?control+1:nullptr;
      const bool connected=flags&2, pc=flags&4, prefetch=flags&8;
      const bool expected=data&&connected&&!pc&&!prefetch&&gap>=2306;
      uint8_t* p=loan.acquire(data,connected,pc,prefetch,gap);
      assert(bool(p)==expected && loan.active==expected);
      if(p) {
        assert(p==control+17);
        assert(!loan.acquire(data,true,false,false,4096));
        assert(!loan.release(data,other) && loan.active);
        memset(p,0x37,512);
        for(unsigned i=0;i<17;++i) assert(control[i]==0xa5);
        assert(control[529]==0xa5);
        assert(loan.release(data,p) && !loan.active);
        assert(!loan.release(data,p));
        assert(loan.acquire(data,true,false,false,2306)==p);
        assert(loan.release(data,p));
      }
      ++loanCases;
    }
  }
  for(uint16_t size:{128,256,512,1024}) for(uint32_t block:{0UL,1UL,255UL,256UL,8191UL,0xffffffUL}) {
    const uint32_t start=block*size;
    unsigned bytes=0, callbacks=0;
    uint32_t pos=0;
    pcLegacyRetryPayload(block,size,
      [&](uint32_t address) {
        assert(address==start+callbacks*512UL);
        ++callbacks;
        pos=address;
      },
      [&](uint8_t* word) {
        word[0]=uint8_t(pos++);
        word[1]=uint8_t(pos++);
      },
      [&](uint8_t byte) { assert(byte==uint8_t(start+bytes)); ++bytes; });
    assert(bytes==size && callbacks==(size+511U)/512U);
    ++frameCases;
  }
  for(uint32_t size:{512UL,1024UL,32768UL,65536UL,1048576UL,4194304UL}) {
    uint16_t left=uint16_t(size>>9);
    uint32_t next=512;
    do {
      uint32_t offset=next-512;
      assert((left>1)==(next<size));
      assert(((next&32767UL)==512)==(!(offset&32767UL)));
      assert(next<=size);
      ++mdCases;
      next+=512;
    } while(--left);
    assert(next==size+512);
  }
  std::printf("PASS: %u ownership cases, %u legacy frame cases, %u MD sector cases\n",
              loanCases,frameCases,mdCases);
}
