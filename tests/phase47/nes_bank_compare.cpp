// SPDX-License-Identifier: GPL-3.0-or-later
#include <stdint.h>
#if !defined(BASELINE_ONLY)
#include "../../Cart_Reader/NesSimpleBankRecipes.h"
#endif
#ifdef SIZE_ONLY
extern void write_prg_byte(uint16_t, uint8_t);
extern void dumpBankPRG(uint16_t, uint16_t, uint16_t);
extern void dumpBankCHR(uint16_t, uint16_t);
#else
#include <cassert>
#include <cstdio>
#include <vector>
struct Event { uint16_t a,b,c,d; bool operator==(const Event& x) const {return a==x.a&&b==x.b&&c==x.c&&d==x.d;} };
static std::vector<Event> events;
static void write_prg_byte(uint16_t addr,uint8_t val) {events.push_back({0,addr,val,0});}
static void dumpBankPRG(uint16_t start,uint16_t end,uint16_t base) {events.push_back({1,start,end,base});}
static void dumpBankCHR(uint16_t start,uint16_t end) {events.push_back({2,start,end,0});}
#endif
#if !defined(CANDIDATE_ONLY)
static void __attribute__((noinline)) dumpMaskedPrgR67_NES(uint16_t count,uint16_t reg,uint8_t mask,uint8_t shift,uint8_t step,uint16_t size,uint16_t base) {
  for (uint16_t i=0;i<count;i+=step) {write_prg_byte(reg,(i&mask)<<shift);dumpBankPRG(0,size,base);}
}
static void __attribute__((noinline)) dumpAddrZeroPrg_NES(uint16_t count,uint16_t reg,uint16_t mask,uint8_t shift,uint16_t size,uint16_t base,uint8_t step=1) {
  for (uint16_t i=0;i<count;i+=step) {write_prg_byte(reg+((i&mask)<<shift),0);dumpBankPRG(0,size,base);}
}
static void dumpSequentialPRGBanks(uint16_t count,uint16_t reg,uint8_t shift,uint16_t bankSize,uint16_t base,uint16_t start=0) {
  for (uint16_t bank=0;bank<count;++bank) {write_prg_byte(reg,bank<<shift);dumpBankPRG(start,bankSize,base);}
}
static void dumpSequentialCHRBanks(uint16_t count,uint16_t reg,uint8_t shift,uint16_t bankSize) {
  for (uint16_t bank=0;bank<count;++bank) {write_prg_byte(reg,bank<<shift);dumpBankCHR(0,bankSize);}
}
static void __attribute__((noinline)) dumpMaskedChrR65_NES(uint16_t banks,uint16_t reg,uint8_t mask,uint16_t bankSize) {
  for (uint16_t i=0;i<banks;++i) {write_prg_byte(reg,i&mask);dumpBankCHR(0,bankSize);}
}
static void __attribute__((noinline)) dumpAddrChrR66_NES(uint16_t banks,uint16_t mask,uint8_t shift) {
  for (uint16_t i=0;i<banks;++i) {write_prg_byte(0x8000|((i&mask)<<shift),0);dumpBankCHR(0,0x2000);}
}
static void __attribute__((noinline)) dumpAddrValueChrR68_NES(uint16_t banks,uint16_t reg,uint16_t mask,uint8_t shift,uint16_t size) {
  for (uint16_t i=0;i<banks;++i) {write_prg_byte(reg+(i&mask),i<<shift);dumpBankCHR(0,size);}
}
#include "nes_legacy_cases.h"
#endif
#if !defined(BASELINE_ONLY)
static bool __attribute__((noinline)) trySimpleNesRomBanks(bool chr,uint16_t mapper,int16_t units,uint16_t base) {
  NesSimpleBankJob job;
  if (!nesSimpleBankJob(chr, mapper, units, job)) return false;
  for (uint16_t i=0;i<job.count;i+=job.step) {
    uint16_t address;
    uint8_t value;
    nesSimpleBankWrite(job,chr,i,address,value);
    write_prg_byte(address,value);
    if (chr) dumpBankCHR(0,job.end);
    else dumpBankPRG(job.start,job.end,base);
  }
  return true;
}
#endif
#ifdef SIZE_ONLY
bool readSimplePrg(uint16_t mapper,int16_t units,uint16_t base) {
#ifdef BASELINE_ONLY
  return legacyPrg(mapper,units,base);
#else
  return trySimpleNesRomBanks(false,mapper,units,base);
#endif
}
bool readSimpleChr(uint16_t mapper,int16_t units) {
#ifdef BASELINE_ONLY
  return legacyChr(mapper,units);
#else
  return trySimpleNesRomBanks(true,mapper,units,0);
#endif
}
#else
int main() {
  unsigned cases=0; uint64_t traceEvents=0;
  for(bool chr:{false,true}) {
    // Test all 16-bit mapper IDs for accidental aliases or lost fallbacks.
    for(uint32_t mapper=0;mapper<=65535;++mapper) {
      events.clear();
      bool expected=chr?legacyChr(mapper,2):legacyPrg(mapper,2,0x8000);
      auto ref=events; events.clear();
      assert(trySimpleNesRomBanks(chr,mapper,2,0x8000)==expected);
      assert(events==ref);
      if(!expected) continue;
      // All normal exponents through the existing 64 MiB mapper range.
      for(unsigned n=0;n<=13;++n) {
        events.clear(); int16_t units=uint16_t(1U<<n);
        assert(chr?legacyChr(mapper,units):legacyPrg(mapper,units,0x8000));
        ref=events;events.clear();
        assert(trySimpleNesRomBanks(chr,mapper,units,0x8000));
        assert(events==ref); ++cases; traceEvents+=events.size();
      }
    }
  }
  std::printf("NES: all 131072 mapper/direction dispatches, %u size traces, %llu events PASS\n",cases,(unsigned long long)traceEvents);
}
#endif
