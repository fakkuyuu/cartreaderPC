// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/PcTimedReplyHeader.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

static uint16_t crc16(uint16_t c, uint8_t b) {
  c ^= uint16_t(b) << 8;
  for (unsigned i=0;i<8;++i) c = uint16_t(c<<1) ^ (c&0x8000 ? 0x1021 : 0);
  return c;
}
struct Input {
  const uint8_t* bytes;
  uint8_t limit, consumed=0, calls=0;
  bool read(uint8_t& value) {
    ++calls;
    if (consumed==limit) return false;
    value=bytes[consumed++];
    return true;
  }
  Input(const uint8_t* p,uint8_t l):bytes(p),limit(l){}
};
// Match the previous pollInput/echoTest/tryStart header reads. Caller
// separately checks the length limits and performs the original recovery.
static bool legacy(Input& input,uint8_t op,uint16_t seq,uint16_t& length,uint16_t& check) {
  check=0xffff; uint8_t r[6];
  for(uint8_t i=0;i<6;i++) { if(!input.read(r[i])) return false; check=crc16(check,r[i]); }
  length=r[4]|(uint16_t(r[5])<<8);
  return r[0]==1 && r[1]==(op|0x80) && r[2]==uint8_t(seq) && r[3]==uint8_t(seq>>8);
}
static unsigned long cases=0;
static void compare(const uint8_t* bytes,uint8_t limit,uint8_t op,uint16_t seq) {
  Input a(bytes,limit),b(bytes,limit);
  uint16_t n=0xabcd,c=0x1234,nn=n,cc=c;
  bool expected=legacy(a,op,seq,n,c);
  bool result=pcReadTimedReplyHeader(op,seq,nn,cc,[&](uint8_t& v){return b.read(v);},crc16);
  assert(result==expected && n==nn && c==cc && a.consumed==b.consumed && a.calls==b.calls);
  ++cases;
}
int main() {
  for(uint8_t op:{1,14,18}) {
    for(uint32_t seq=0;seq<65536;++seq) {
      uint8_t h[]={1,uint8_t(op|0x80),uint8_t(seq),uint8_t(seq>>8),65,0};
      compare(h,6,op,seq);
    }
    for(uint16_t seq:{0,1,255,256,65535})for(uint16_t len:{0,1,17,65,66,512,513,528,529,65535}) {
      uint8_t h[]={1,uint8_t(op|0x80),uint8_t(seq),uint8_t(seq>>8),uint8_t(len),uint8_t(len>>8)};
      for(uint8_t limit=0;limit<=6;++limit)compare(h,limit,op,seq);
      for(uint8_t p=0;p<6;++p)for(uint8_t bit=0;bit<8;++bit) {
        h[p]^=uint8_t(1U<<bit); compare(h,6,op,seq); h[p]^=uint8_t(1U<<bit);
      }
    }
  }
  std::printf("Timed CRPC reply header: %lu cases PASS\n",cases);
}
