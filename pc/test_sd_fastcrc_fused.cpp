// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdFastCrcFused.h"
#include "SnesSdFastCrc.h"
#include <cassert>
#include <cstdio>
#include <vector>

static uint32_t step(uint32_t crc, uint8_t value) {
  crc ^= value;
  for (unsigned i=0;i<8;++i) crc=(crc>>1)^((crc&1)?0xedb88320UL:0);
  return crc;
}
static uint32_t update(const uint8_t* data,uint32_t raw,uint16_t& sum) {
  sum=0;
  for(unsigned i=0;i<512;++i){raw=step(raw,data[i]);sum+=data[i];}
  return raw;
}
struct File {
  bool pc=false,open=true,regular=true;
  size_t limit=1024;
  uint32_t pos=0;
  std::vector<uint8_t> data;
  bool isPc(){return pc;} bool isOpen(){return open;} bool isFile(){return regular;}
  uint32_t curPosition(){return pos;} uint32_t fileSize(){return data.size();}
  size_t write(const uint8_t* src,size_t n){n=n<limit?n:limit;data.insert(data.end(),src,src+n);pos+=n;return n;}
};
int main(){
  unsigned streams=0,failures=0,prefetch=0;
  uint8_t block[1024];for(unsigned i=0;i<1024;++i)block[i]=uint8_t(i*13+7);
  for(unsigned size:{512,1024,1536,65536,1048576}) for(unsigned chunk:{512,1024}){
    if(size%chunk)continue;
    File f;SdRomFastStream s;assert(s.begin(f,size));
    for(unsigned off=0;off<size;off+=chunk) assert(s.write(f,block,chunk,update));
    uint32_t crc=0xffffffffUL;uint16_t sum=0;
    for(auto b:f.data){crc=step(crc,b);sum+=b;}
    assert(s.complete(size)&&s.raw==crc&&s.sum==sum);++streams;
  }
  for(unsigned fail=0;fail<9;++fail){
    File f;SdRomFastStream s;unsigned size=1024;
    switch(fail){case 0:f.pc=true;break;case 1:f.open=false;break;case 2:f.regular=false;break;
      case 3:f.pos=1;break;case 4:f.data.push_back(1);break;case 5:size=0;break;case 6:size=511;break;}
    if(fail<=6){assert(!s.begin(f,size)&&!s.total);}
    else {assert(s.begin(f,size));if(fail==7)f.limit=511;else f.pos=512;
      assert(!s.write(f,block,512,update)&&s.bytes==0&&s.raw==0xffffffffUL&&s.sum==0);}
    ++failures;
  }
  // Simulate same-bank ping-pong with missed callbacks. A miss never
  // consumes speculative data/CRC; last sector of each bank is plain.
  for(unsigned bankBytes:{32768,65536}) for(unsigned missEvery:{0,1,3,17}){
    const unsigned size=bankBytes*3;
    SnesSdFastCrcState s;s.begin(size);uint32_t ref=0xffffffffUL;uint16_t sum=0;
    std::vector<uint8_t> rom(size);
    for(unsigned i=0;i<size;++i)rom[i]=uint8_t(i*11+(i>>9)*3);
    uint8_t buffers[2][512];unsigned active=0;bool ready=false;
    for(unsigned off=0;off<size;off+=512){
      if(!ready)for(unsigned i=0;i<512;++i)buffers[active][i]=rom[off+i];
      bool more=(off+512)%bankBytes!=0;
      bool hit=more&&(!missEvery||(off/512)%missEvery!=0);
      SdFastCrcCandidate candidate{s.raw,0};
      if(hit){candidate.raw=update(buffers[active],s.raw,candidate.sum);for(unsigned i=0;i<512;++i)buffers[active^1][i]=rom[off+512+i];}
      else {candidate.raw=0;candidate.sum=999;candidate.raw=update(buffers[active],s.raw,candidate.sum);}
      for(unsigned i=0;i<512;++i){assert(buffers[active][i]==rom[off+i]);ref=step(ref,rom[off+i]);sum+=rom[off+i];}
      s.acceptSector(candidate.raw,candidate.sum);ready=hit;if(hit)active^=1;
    }
    assert(s.complete(size)&&s.raw==ref&&s.checksum()==sum);++prefetch;
  }
  std::printf("PASS: %u exact streams, %u rejection cases, %u bank/prefetch models\n",streams,failures,prefetch);
}
