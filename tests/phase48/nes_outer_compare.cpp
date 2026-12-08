// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/NesOuterBanks.h"
#include "legacy_mmc3_outer.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <initializer_list>

struct Trace {
  uint32_t event[12];
  uint8_t used = 0;
  void write(uint16_t addr, uint8_t val) {
    assert(used < 12);
    event[used++] = uint32_t(addr) << 8 | val;
  }
  void compare(const Trace& other) const {
    assert(used == other.used);
    for (uint8_t j = 0; j < used; ++j) assert(event[j] == other.event[j]);
  }
};
static void compareOuter(bool chr, uint16_t mapper, uint16_t i, uint16_t banks) {
  Trace a, b;
  auto oldWrite = [&](uint16_t addr, uint8_t val) { a.write(addr,val); };
  auto newWrite = [&](uint16_t addr, uint8_t val) { b.write(addr,val); };
  if (chr) legacyChrOuter(mapper,i,oldWrite);
  else legacyPrgOuter(mapper,i,banks,oldWrite);
  nesMmc3OuterBank(chr,mapper,i,banks,newWrite);
  a.compare(b);
}

struct Bus {
  uint8_t pattern;
  uint16_t bank = 0;
  uint64_t reads = 0, hash = 1469598103934665603ULL;
  std::vector<uint32_t> writes;
  explicit Bus(uint8_t p) : pattern(p) {}
  uint8_t read(uint16_t address) {
    ++reads;
    hash = (hash ^ address) * 1099511628211ULL;
    // Full hit, alternating hit/miss, all miss, and matches late in scan.
    if (pattern == 0) return uint8_t(address);
    if (pattern == 1) return bank & 1 ? 255 : uint8_t(bank);
    if (pattern == 2) return 255;
    return uint8_t(address >> 6);
  }
  void write(uint16_t address,uint8_t value) { writes.push_back(uint32_t(address)<<8 | value); }
  void dump() { writes.push_back(0x1000000UL | bank); ++bank; }
};
// Original three loops with explicit AVR-width operands. Keep the sticky
// busConflict flag outside the bank loop and compare before byte truncation.
static void legacyConflict(Bus& bus, uint16_t count, uint8_t mode) {
  bool conflict = true;
  for (uint16_t i=0; i<count; ++i) {
    if (mode==0) {
      for(uint16_t x=0;x<0x8000;++x) if(bus.read(uint16_t(0xc000+x))==i) {
        bus.write(uint16_t(0xc000+x),i); conflict=false; break;
      }
      if(conflict)bus.write(uint16_t(0xc000+i),i);
    } else if (mode==1) {
      for(uint16_t x=0;x<0x4000;++x) if(bus.read(uint16_t(0xc000+x))==uint16_t(i<<2)) {
        bus.write(uint16_t(0xc000+x),i<<2); conflict=false; break;
      }
      if(conflict)bus.write(uint16_t(0x8000+i),i<<2);
    } else {
      for(uint16_t x=0;x<0x8000;++x) if(bus.read(uint16_t(0x8000+x))==i) {
        bus.write(uint16_t(0x8000+x),i); conflict=false; break;
      }
      if(conflict)bus.write(uint16_t(0x8000+i),i);
    }
    bus.dump();
  }
}
int main() {
  uint32_t cases=0;
  const uint16_t ids[]={12,37,44,47,49,52,115,248,116,126,422,534,134,176,245,315,351,366,224,268,995,996,997,998,999};
  for(bool chr:{false,true}) {
    for(uint32_t id=0;id<65536;++id) {
      compareOuter(chr,id,0x3a5,0x800); ++cases;
    }
    for(auto id:ids)for(uint32_t i=0;i<65536;++i) {
      compareOuter(chr,id,i,0x800); ++cases;
    }
  }
  for(uint16_t banks:{0,1,2,16,64,128,512,1024,4096,8192,65535}) {
    for(uint32_t i=0;i<65536;++i) {
      compareOuter(false,997,i,banks); ++cases;
    }
  }
  unsigned conflictCases=0;
  uint64_t reads=0;
  for(uint8_t mode=0;mode<3;++mode)for(uint8_t pattern=0;pattern<4;++pattern) {
    for(uint16_t count:{0,1,2,8,64,300}) {
      Bus a(pattern),b(pattern);
      legacyConflict(a,count,mode);
      nesBusConflictBanks(count,mode==2?0x8000:0xc000,mode==1?0x4000:0x8000,
        mode==0?0xc000:0x8000,mode==1?2:0,
        [&](uint16_t addr){return b.read(addr);},
        [&](uint16_t addr,uint8_t v){b.write(addr,v);},[&](){b.dump();});
      assert(a.reads==b.reads && a.hash==b.hash && a.writes==b.writes && a.bank==b.bank);
      reads+=a.reads; ++conflictCases;
    }
  }
  std::printf("MMC3: %lu ordered traces; bus conflicts: %u cases, %llu reads PASS\n",(unsigned long)cases,conflictCases,(unsigned long long)reads);
}
