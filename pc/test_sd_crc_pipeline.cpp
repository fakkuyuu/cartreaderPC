// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdCrcPipeline.h"
#include "SdCrcReadback.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static uint32_t table[256], ticks, asmCalls;
static uint32_t reference(const uint8_t* data, size_t n, uint32_t crc) {
  while (n--) {
    crc ^= *data++;
    for (unsigned k=0; k<8; ++k)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
  }
  return crc;
}
static const uint8_t* incoming;
extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t* dst, uint32_t crc,
                                          const uint32_t* t) {
  assert(t == table && incoming);
  ++asmCalls;
  memmove(dst, incoming, 512);
  return reference(dst, 512, crc);
}

struct File {
  SdCrcPipeline& pipe;
  std::vector<uint8_t> data;
  size_t pos = 0;
  unsigned mode = 0, reads = 0;
  explicit File(SdCrcPipeline& p) : pipe(p) {}
  int read(uint8_t* dst, size_t count) {
    ++reads; ticks += 19;
    if (mode == 1 && reads == 2) return 0; // early EOF
    if (mode == 2 && reads == 2) return -1;
    count = std::min(count, data.size()-pos);
    if (!count) return 0;
    if (count == 512) {
      uint8_t metadata[512];
      assert(!pipe.receive(metadata, 512));
      incoming = data.data()+pos;
      if (mode == 3 || (mode == 4 && reads%2)) { // cache copy
        memcpy(dst, incoming, count);
      } else {
        const bool used = pipe.receive(dst, count);
        if (!used) memcpy(dst, incoming, count);
        if (mode == 5) { // repeated direct receive must invalidate candidate
          assert(!pipe.receive(dst, count));
          memcpy(dst, incoming, count);
        }
        if (mode == 6 && reads == 2) return -1; // failed after receive
        if (mode == 7 && reads == 2) { // partial result after candidate
          pos += 511; return 511;
        }
      }
    } else {
      assert(!pipe.receive(dst, count));
      memcpy(dst, data.data()+pos, count);
    }
    pos += count;
    return int(count);
  }
};
int main() {
  for (unsigned i=0; i<256; ++i) { uint8_t b=i; table[i]=reference(&b,1,0); }
  unsigned cases=0;
  for (size_t size : {0, 1, 511, 512, 513, 1024, 1027, 8192}) {
    for (unsigned mode=0; mode<=7; ++mode) {
      for (bool enabled : {false, true}) {
        for (bool profile : {false, true}) {
          SdCrcPipeline pipe;
          File f(pipe); f.data.resize(size); f.mode=mode;
          for (size_t i=0; i<size; ++i) f.data[i]=uint8_t(i*37+(i>>8));
          pipe.begin(enabled ? table : nullptr);
          uint8_t buffer[512];
          ticks=0xffffff80UL; asmCalls=0;
          const auto result=readSdCrc32(f, buffer, sizeof(buffer), uint32_t(size), profile,
            [&](const uint8_t* p, size_t n, uint32_t crc) {
              if (!pipe.take(p,n,crc)) { ticks+=uint32_t(n)*3; crc=reference(p,n,crc); }
              return crc;
            }, [](){ return ticks; },
            [&](uint8_t* p,size_t n,uint32_t crc){ pipe.prepare(p,n,crc); });
          const uint32_t accepted=pipe.end();
          const bool failed=(mode==1&&size>512)||(mode==2&&size>0)||(mode==6&&size>=1024);
          assert(result.complete==!failed);
          if (!failed) {
            assert(result.bytes==size);
            assert(result.crc==~reference(f.data.data(),size,0xffffffffUL));
          }
          assert(accepted<=asmCalls);
          if (!enabled || mode==3 || mode==5) assert(accepted==0);
          if (!enabled || mode==3) assert(asmCalls==0);
          if (enabled && mode==0) assert(accepted==size/512);
          assert(!pipe.receive(buffer,512));
          ++cases;
        }
      }
    }
  }
  // Direct API edge cases, stale candidate and mismatch cannot be committed.
  SdCrcPipeline p; uint8_t data[512]={}, other[512]={}; uint32_t crc=17;
  incoming=data; p.begin(table); p.prepare(data,512,crc);
  assert(p.receive(data,512)); assert(!p.take(other,512,crc)&&crc==17);
  assert(!p.take(data,512,crc)); ++cases;
  p.prepare(data,512,crc); assert(p.receive(data,512));
  p.prepare(data,512,crc); assert(!p.take(data,512,crc)); ++cases;
  p.prepare(data,512,crc); assert(p.receive(data,512));
  assert(!p.take(data,511,crc)); assert(p.end()==0); ++cases;
  printf("PASS: %u pipeline scope/readback mock cases\n",cases);
}
