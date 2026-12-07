// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Cart_Reader/GbaSdPreallocate.h"
#include "../Cart_Reader/GbaSdSeqProbe.h"
#include "../Cart_Reader/GbaSdSeqIndexedProbe.h"
#include "../Cart_Reader/SdWritePrefetch.h"
#include "../Cart_Reader/SnesSdFastRomPlan.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

struct File {
  bool open = true, writable = true, file = true, err = false, allocate = true, seek = true;
  uint32_t pos = 0, length = 0;
  unsigned attempts = 0;
  bool isOpen() const { return open; }
  bool isWritable() const { return writable; }
  bool isFile() const { return file; }
  uint32_t curPosition() const { return pos; }
  uint32_t dataLength() const { return length; }
  bool getWriteError() const { return err; }
  bool preAllocate(uint32_t n) { ++attempts; if (allocate) length = n; return allocate; }
  bool seekSet(uint32_t n) { if (seek) pos = n; return seek; }
};

static unsigned callbacks;
static uint32_t seenAddress;
static void prefetch(const uint8_t* src, uint8_t* dst, uint32_t address) {
  ++callbacks;
  seenAddress = address;
  memcpy(dst, src, 512);
}
int main() {
  unsigned cases = 0;
  { File f; assert(gbaSdPreallocate(f, 1024) == GBA_SD_PREALLOC_READY); assert(f.length == 1024 && !f.pos && f.attempts == 1); ++cases; }
  for (unsigned fault = 0; fault < 6; ++fault) {
    File f;
    uint32_t size = 1024;
    if (fault == 0) size = 0;
    if (fault == 1) size = 513;
    if (fault == 2) f.open = false;
    if (fault == 3) f.writable = false;
    if (fault == 4) f.pos = 1;
    if (fault == 5) f.length = 1;
    assert(gbaSdPreallocate(f, size) == GBA_SD_PREALLOC_SKIP && !f.attempts);
    ++cases;
  }
  for (unsigned fault = 0; fault < 3; ++fault) {
    File f;
    if (fault == 0) f.err = true;
    if (fault == 1) f.allocate = false;
    if (fault == 2) f.seek = false;
    assert(gbaSdPreallocate(f, 1024) == GBA_SD_PREALLOC_FAILED);
    ++cases;
  }

  uint8_t src[512], dst[512], other[512];
  memset(src, 0xab, sizeof(src));
  SdWritePrefetch pipe;
  for (unsigned fault = 0; fault < 6; ++fault) {
    callbacks = 0;
    pipe.arm(src, dst, fault == 0 ? 513 : 512, prefetch);
    if (fault == 1) assert(!pipe.send(other, 512));
    else if (fault == 2) assert(!pipe.send(src, 511));
    else if (fault != 0) {
      assert(pipe.send(src, 512));
      assert(callbacks == 1 && seenAddress == 512 && !memcmp(src, dst, 512));
      if (fault == 3) assert(!pipe.send(src, 512));
    }
    const bool valid = pipe.finish(fault == 4 ? 511 : 512);
    assert(valid == (fault == 5));
    assert(!pipe.send(src, 512));
    ++cases;
  }

  for (uint16_t n = 1; n <= 128; ++n) {
    SnesSdFastRomPlan plan;
    const uint16_t mbit = n / 4;
    const bool ok = snesSdFastRomPlan(true, false, false, 0, n, mbit, false, plan);
    assert(ok == (n % 4 == 0));
    if (ok) assert(plan.size == uint32_t(n) * 32768UL);
    ++cases;
  }
  { SnesSdFastRomPlan p; assert(!snesSdFastRomPlan(true,false,false,0,96,24,true,p)); ++cases; }
  { SnesSdFastRomPlan p; assert(!snesSdFastRomPlan(true,false,true,0,32,8,false,p)); ++cases; }
  { SnesSdFastRomPlan p; assert(snesSdFastRomPlan(false,false,false,52,32,16,false,p,true) && p.firstBank == 192); ++cases; }

  for (uint16_t i = 0; i < 512; ++i) src[i] = uint8_t(i * 7);
  auto read = [&src](uint8_t i) { return gbaSdIndexedWord(src + uint16_t(i) * 2); };
  assert(gbaSdSeqVerifyIndexed(src, true, read));
  assert(gbaSdSeqVerifyIndexed(src, false, read));
  auto wrong = [&src](uint8_t i) { return uint16_t(gbaSdIndexedWord(src + uint16_t(i) * 2) ^ (i == 127)); };
  assert(!gbaSdSeqVerifyIndexed(src, true, wrong));
  assert(!gbaSdSeqVerifyIndexed(src, false, wrong));
  assert(gbaSdSeqFullProbe(0) && gbaSdSeqFullProbe(0x1fe00UL) && gbaSdSeqFullProbe(0x20000UL));
  assert(!gbaSdSeqFullProbe(0x800UL));
  cases += 6;
  printf("%u standalone SD helper cases passed\n", cases);
}
