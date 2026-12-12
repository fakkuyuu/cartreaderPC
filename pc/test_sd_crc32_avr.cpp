// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdCrc32Avr.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <vector>

static uint32_t table[256];
static uint32_t randomState=0x52b17c99UL;
static uint32_t nextRandom() {
  randomState ^= randomState << 13;
  randomState ^= randomState >> 17;
  randomState ^= randomState << 5;
  return randomState;
}
static uint32_t reference(const uint8_t* p, size_t n, uint32_t c) {
  while(n--) {
    c ^= *p++;
    for(unsigned k=0;k<8;++k) c=(c>>1)^((c&1)?0xedb88320UL:0);
  }
  return c;
}
// Model the four rotated register steps of the AVR loop, separately from
// the portable fallback. Actual AVR instruction execution requires AVR tools.
static uint32_t model(const uint8_t* p,size_t n,uint32_t crc) {
  uint8_t c[4];
  for(unsigned k=0;k<4;++k) c[k]=uint8_t(crc>>(8*k));
  unsigned a=0;
  while(n--) {
    uint32_t t=table[c[a]^*p++];
    for(unsigned k=1;k<=3;++k) c[(a+k)&3]^=uint8_t(t>>(8*(k-1)));
    c[a]=uint8_t(t>>24);
    a=(a+1)&3;
  }
  uint32_t result=0;
  for(unsigned k=0;k<4;++k) result|=uint32_t(c[(a+k)&3])<<(8*k);
  return result;
}
int main() {
  for(unsigned i=0;i<256;++i) {uint8_t b=i;table[i]=reference(&b,1,0);}
  const uint8_t check[]="123456789";
  assert(~sdCrc32RamUpdate(check,9,0xffffffffUL,table)==0xcbf43926UL);
  assert(~model(check,9,0xffffffffUL)==0xcbf43926UL);
  unsigned cases=0;
  std::vector<uint8_t> bytes(4104);
  for(size_t i=0;i<bytes.size();++i)bytes[i]=uint8_t(nextRandom());
  for(size_t n=0;n<=1024;++n) {
    for(size_t off=0;off<4;++off) {
      const uint32_t seed=nextRandom();
      const uint32_t expected=reference(bytes.data()+off,n,seed);
      assert(sdCrc32RamUpdate(bytes.data()+off,n,seed,table)==expected);
      assert(model(bytes.data()+off,n,seed)==expected);
      ++cases;
    }
  }
  for(unsigned i=0;i<2048;++i) {
    const size_t n=nextRandom()%4097;
    const size_t off=nextRandom()%8;
    const size_t split=nextRandom()%(n+1);
    const uint32_t seed=nextRandom();
    const uint8_t* p=bytes.data()+off;
    const uint32_t expected=reference(p,n,seed);
    assert(sdCrc32RamUpdate(p,n,seed,table)==expected);
    assert(sdCrc32RamUpdate(p+split,n-split,sdCrc32RamUpdate(p,split,seed,table),table)==expected);
    assert(model(p,n,seed)==expected);
    ++cases;
  }
  printf("PASS: %u CRC32 fallback/register model cases (not AVR execution)\n",cases);
}
