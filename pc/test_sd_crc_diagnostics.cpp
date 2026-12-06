// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdio>
#include <cstring>
#include <stdint.h>
#define __AVR_ATmega2560__ 1
#define HW3 1
#define SPI_DRIVER_SELECT 3
#define OPTION_SD_CRC32_PIPELINE 1
#define OPTION_SD_CRC32_FUSED_ALIGNED 1
#define SPR0 0
#define SPR1 1
#define SPI2X 0
#define _BV(bit) (1U << (bit))
static uint8_t SPCR, SPSR;
#include "SdCrcPipeline.h"

static unsigned oldCalls, newCalls;
extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t* dst, uint32_t crc,
                                         const uint32_t*) {
  ++oldCalls; memset(dst, 0x7b, 512); return crc ^ 0x12345678UL;
}
extern "C" uint32_t sdSpiReceiveCrc512AlignedAvr(uint8_t* dst, uint32_t crc,
                                                const uint32_t* table) {
  assert(sdCrcCanUseAligned(table, true));
  ++newCalls; memset(dst, 0x7b, 512); return crc ^ 0x12345678UL;
}
int main() {
  unsigned cases=0;
  alignas(256) uint8_t space[2048];
  for (unsigned offset=0; offset<256; ++offset) {
    for (unsigned mode=0; mode<4; ++mode) {
      memset(space,0xa5,sizeof(space));
      unsigned gaps=0,allocs=0,releases=0,copies=0;
      void* raw=space+1536;
      void* block=space+offset;
      SdCrcAlignmentReport report={-32768,-32768,0};
      uint32_t* table=sdCrcTryAlignedTable(raw,
          [&]() { return ++gaps==1 ? (mode==1?2305:2306) : (mode==3?1023:1024); },
          [&](size_t n)->void* { assert(n==1279); ++allocs; return mode==2?nullptr:block; },
          [&](void* p) { assert(p==block); ++releases; },
          [&](uint32_t* p) { assert(sdCrcCanUseAligned(p,true)); ++copies; memset(p,0x3a,1024); }, &report);
      assert(report.status==(mode==0?4:mode));
      assert(report.before==(mode==1?2305:2306));
      assert(report.after==(mode==0?1024:mode==3?1023:-32768));
      if (mode==0) {
        assert(table && raw==block && allocs==1 && gaps==2 && copies==1 && releases==0);
        const size_t start=reinterpret_cast<uint8_t*>(table)-space;
        assert(start>=offset && start-offset<=255 && start+1024<=offset+1279);
        for (unsigned i=0;i<sizeof(space);++i)
          assert(space[i]==(i>=start && i<start+1024?0x3a:0xa5));
      } else {
        assert(!table && !raw && !copies && allocs==(mode!=1) && releases==(mode==3));
      }
      ++cases;
    }
  }
  alignas(256) uint32_t tables[320];
  uint8_t dst[514], other[514];
  for (unsigned align=0;align<2;++align) {
    for (unsigned spr=0;spr<4;++spr) {
      for (unsigned twice=0;twice<2;++twice) {
        for (unsigned mode=0;mode<8;++mode) {
          SPCR=spr|0x50; SPSR=twice|0x80;
          const bool fast=!align && !spr && twice;
          SdCrcPipeline pipeline;
          oldCalls=newCalls=0;
          pipeline.begin(mode==5?nullptr:tables+align);
          memset(dst,0x66,sizeof(dst));
          uint32_t crc=0xffffffffUL;
          pipeline.prepare(dst+1,mode==6?511:512,crc);
          assert(!pipeline.receive(other+1,512));
          assert(!pipeline.receive(dst+1,511));
          const bool invoked=mode!=4 && mode!=5 && mode!=6;
          if (mode!=4) assert(pipeline.receive(dst+1,512)==invoked);
          if (mode==1) assert(!pipeline.receive(dst+1,512));
          const bool valid=mode==0 || mode==7;
          assert(pipeline.take(mode==3?other+1:dst+1,mode==2?511:512,crc)==valid);
          assert(crc==(valid?(0xffffffffUL^0x12345678UL):0xffffffffUL));
          assert(newCalls==unsigned(invoked && fast) && oldCalls==unsigned(invoked && !fast));
          assert(dst[0]==0x66 && dst[513]==0x66);
          SPCR=3; SPSR=0;
          uint32_t aligned=99; uint8_t spi=99;
          assert(pipeline.end(&aligned,&spi)==unsigned(valid));
          assert(aligned==unsigned(valid && fast));
          assert(spi==(invoked?(spr|twice*4):255));
          assert(!pipeline.receive(dst+1,512));
          pipeline.begin(tables);
          assert(pipeline.end(&aligned,&spi)==0 && aligned==0 && spi==255);
          ++cases;
        }
      }
    }
  }
  // First observed candidate must survive a later SPI divider change.
  SdCrcPipeline pipeline;
  pipeline.begin(tables);
  uint32_t crc=0xffffffffUL, aligned=99;
  uint8_t spi=99;
  SPCR=0; SPSR=1;
  pipeline.prepare(dst+1,512,crc);
  assert(pipeline.receive(dst+1,512) && pipeline.take(dst+1,512,crc));
  SPCR=1; SPSR=0;
  pipeline.prepare(dst+1,512,crc);
  assert(pipeline.receive(dst+1,512) && pipeline.take(dst+1,512,crc));
  assert(pipeline.end(&aligned,&spi)==2 && aligned==1 && spi==4);
  ++cases;
  std::printf("PASS: %u allocation/diagnostic/dispatch cases\n",cases);
}
