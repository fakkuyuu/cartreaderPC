// SPDX-License-Identifier: GPL-3.0-or-later
#include "GbaSdFastCrc.h"
#include "SnesSdFastCrc.h"
#include <cassert>
#include <cstdio>
#include <vector>

static uint32_t table[256];
static void makeTable() {
  for (unsigned i=0; i<256; ++i) {
    uint32_t crc=i;
    for (unsigned j=0; j<8; ++j) crc=(crc>>1)^((crc&1)?0xedb88320UL:0);
    table[i]=crc;
  }
}
static uint32_t crcBlock(const uint8_t* p,uint32_t crc) {
  for(unsigned i=0;i<512;++i) crc=(crc>>8)^table[uint8_t(crc)^p[i]];
  return crc;
}
static uint32_t refCrc(const std::vector<uint8_t>& data) {
  uint32_t crc=0xffffffffUL;
  for(uint8_t v:data) {
    crc^=v;
    for(unsigned j=0;j<8;++j) crc=(crc>>1)^((crc&1)?0xedb88320UL:0);
  }
  return crc;
}
static uint16_t refChecksum(const std::vector<uint8_t>& data) {
  const uint32_t mbit=data.size()/131072UL;
  uint32_t base=data.size(),factor=1;
  if(mbit==10 || mbit==12 || mbit==20 || mbit==24) {
    base=mbit>16?2097152UL:1048576UL;
    factor=base/(data.size()-base);
  }
  uint32_t sum=0;
  for(uint32_t i=0;i<data.size();++i) sum+=uint32_t(data[i])*(i<base?1:factor);
  return uint16_t(sum);
}
struct MockFile {
  std::vector<uint8_t> data;
  size_t limit=512;
  uint32_t pos=0,extraSize=0;
  bool ok=true,closed=false;
  size_t write(const uint8_t* p,size_t n) {
    n=n<limit?n:limit;
    data.insert(data.end(),p,p+n); pos+=n; return n;
  }
  uint32_t curPosition() const {return pos;}
  uint32_t fileSize() const {return data.size()+extraSize;}
  bool closePhysicalDumpChecked(){closed=true;return ok;}
};
int main(){
  makeTable();
  unsigned plans=0,streams=0;
  for(bool lo:{false,true}) for(uint16_t mb=1;mb<=32;++mb) {
    const uint16_t banks=mb*(lo?4:2);
    SnesSdFastRomPlan plan;
    for(int chip=0;chip<=2;++chip) {
      assert(snesSdFastRomPlan(lo,!lo,false,chip,banks,mb,false,plan));
      assert(plan.firstBank==(lo?(mb>24?128:0):192));
      assert(plan.endBank==plan.firstBank+banks && plan.endBank<=256);
      assert(plan.firstAddress==(lo?32768:0) && plan.size==uint32_t(mb)*131072UL);
      assert(!snesSdFastRomPlan(lo,!lo,true,chip,banks,mb,false,plan));
      assert(!snesSdFastRomPlan(lo,!lo,false,chip,banks+1,mb,false,plan));
      ++plans;
    }
    for(int chip:{-1,3,19,52,53,67,69,85,243,245,249})
      assert(!snesSdFastRomPlan(lo,!lo,false,chip,banks,mb,false,plan));
    assert(snesSdFastRomPlan(lo,!lo,false,0,banks,mb,false,plan));
    MockFile file; SnesSdFastCrcState state; state.begin(plan.size);
    uint32_t rng=0x12345678UL+mb+(lo?100:0); uint8_t sector[512];
    for(uint32_t offset=0;offset<plan.size;offset+=512) {
      for(auto& b:sector) {rng^=rng<<13; rng^=rng>>17; rng^=rng<<5; b=uint8_t(rng);}
      assert(state.writeSector(file,sector,crcBlock));
      assert(state.bytes==offset+512);
    }
    assert(!state.writeSector(file,sector,crcBlock));
    assert(state.raw==refCrc(file.data));
    assert(state.checksum()==refChecksum(file.data));
    assert(state.closeComplete(file,plan.size)&&file.closed);
    ++streams;
  }
  SnesSdFastRomPlan plan;
  assert(!snesSdFastRomPlan(true,false,false,0,96,24,true,plan));
  assert(!snesSdFastRomPlan(false,false,false,0,32,16,false,plan));
  assert(!snesSdFastRomPlan(true,true,false,0,32,8,false,plan));
  assert(!snesSdFastRomPlan(true,false,false,0,0,0,false,plan));
  assert(!snesSdFastRomPlan(true,false,false,0,129,32,false,plan));
  uint8_t sector[512]={};
  for(int fail=0;fail<5;++fail) {
    MockFile file; SnesSdFastCrcState state; state.begin(512);
    if(fail==0) {
      file.limit=511;
      assert(!state.writeSector(file,sector,crcBlock));
      assert(state.raw==0xffffffffUL && state.bytes==0 && state.checksum()==0);
    } else if(fail!=1) {
      assert(state.writeSector(file,sector,crcBlock));
      if(fail==2) file.extraSize=1;
      if(fail==3) file.pos=511;
      if(fail==4) file.ok=false;
    }
    assert(!state.closeComplete(file,512)&&file.closed);
  }
  // A legitimate raw-zero CRC still represents a complete stream.
  MockFile zero; SnesSdFastCrcState s; s.begin(512);
  assert(s.writeSector(zero,sector,[](const uint8_t*,uint32_t){return uint32_t(0);}));
  assert(s.raw==0 && s.closeComplete(zero,512));
  GbaSdFastCrcState gba; gba.reset();
  sector[255]=0x5a; assert(gba.prepare(sector,0,512,true));
  for(unsigned i=256;i<512;++i) assert(sector[i]==0x5a);
  gba.accept(0); assert(gba.complete(512) && gba.raw==0);
  gba.reset(); assert(gba.raw==0xffffffffUL && gba.bytes==0 && gba.paddingByte==0);
  assert(!gba.prepare(sector,512,1024,false));
  std::printf("PASS: %u accepted mapping plans, %u full streams, mirror and failure cases\n",plans,streams);
}
