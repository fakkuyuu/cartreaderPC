#include "NesSdDumpP54.h"
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
static uint32_t crc32raw(uint32_t raw, uint8_t v) {
  raw ^= v;
  for (unsigned n=0; n<8; ++n)
    raw = (raw >> 1) ^ ((raw & 1) ? 0xedb88320UL : 0UL);
  return raw;
}
int main() {
  assert(nesDumpExpectedBytesP54(0,1,16)==24592);
  assert(nesDumpExpectedBytesP54(1,0,0)==32768);
  assert(nesDumpExpectedBytesP54(4,3,16)==294928);
  assert(nesDumpExpectedBytesP54(16,0,16)==0);
  unsigned cases=0;
  for (unsigned h : {0U,16U}) {
    for (unsigned p=0;p<=8;++p) {
      for(unsigned c=0;c<=6;++c) {
        const uint32_t total=nesDumpExpectedBytesP54(p,c,h);
        NesSdDumpP54 d;
        d.begin(total,h,true);
        unsigned marks=0;
        while(d.written<total) {
          if(d.advance512()) {
            ++marks;
            assert(d.written<total);
          }
        }
        assert(marks==(total>=131072UL?4U:0U));
        assert(d.supplied(total,total,h));
        assert(!d.supplied(total-1,total,h));
        assert(!d.supplied(total,total+512,h));
        d.raw=0;
        assert(d.supplied(total,total,h)); // legitimate raw zero
        d.advance512();
        assert(!d.supplied(total+512,total+512,h));
        d.begin(total,h,false);
        d.written=total;
        assert(!d.supplied(total,total,h)); // preexisting data
        ++cases;
      }
    }
  }
  NesSdDumpP54 d;
  d.begin(16+512,16,true);
  uint32_t expected=0xffffffffUL;
  for(unsigned i=0;i<512;++i) {
    const uint8_t v=uint8_t(i*13U);
    d.raw=crc32raw(d.raw,v);
    expected=crc32raw(expected,v);
  }
  assert(!d.advance512() && d.raw==expected && d.supplied(528,528,16));
  const char* check="123456789";
  uint32_t raw=0xffffffffUL;
  while(*check) raw=crc32raw(raw,uint8_t(*check++));
  assert(~raw==0xcbf43926UL);
  std::printf("NES SD progress and CRC eligibility: %u capacity cases; header offset and fallback passed\n",cases);
}
