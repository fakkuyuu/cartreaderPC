// SPDX-License-Identifier: GPL-3.0-or-later
#include "GbaSdPreallocate.h"
#include <cassert>
#include <cstdio>

struct File {
  bool opened=true, regular=true, writable=true, error=false;
  bool allocOk=true, seekOk=true, shortReserve=false, badSeek=false, lateError=false;
  uint64_t pos=0, length=0;
  unsigned allocations=0, seeks=0;
  bool isOpen() const { return opened; }
  bool isFile() const { return regular; }
  bool isWritable() const { return writable; }
  uint64_t curPosition() const { return pos; }
  uint64_t dataLength() const { return length; }
  bool getWriteError() const { return error; }
  bool preAllocate(uint32_t total) {
    ++allocations;
    length=shortReserve ? total-1 : total;
    return allocOk;
  }
  bool seekSet(uint32_t offset) {
    ++seeks; pos=badSeek ? offset+1 : offset;
    if (lateError) error=true;
    return seekOk;
  }
};
int main() {
  unsigned cases=0;
  for (uint32_t total=512; total<=32UL*1024*1024; total*=2) {
    for (unsigned mode=0; mode<15; ++mode) {
      File f;
      uint32_t n=total;
      switch(mode) {
        case 1: n=0; break;
        case 2: n=total+1; break;
        case 3: f.opened=false; break;
        case 4: f.regular=false; break;
        case 5: f.writable=false; break;
        case 6: f.pos=1; break;
        case 7: f.length=1; break;
        case 8: f.error=true; break;
        case 9: f.allocOk=false; break;
        case 10: f.shortReserve=true; break;
        case 11: f.seekOk=false; break;
        case 12: f.badSeek=true; break;
        case 13: f.lateError=true; break;
        case 14: f.length=0x100000000ULL; break;
      }
      const auto status=gbaSdPreallocate(f,n);
      if (mode==0) {
        assert(status==GBA_SD_PREALLOC_READY && f.allocations==1 && f.seeks==1);
        assert(f.pos==0 && f.length==total);
      } else if (mode<=7 || mode==14) {
        assert(status==GBA_SD_PREALLOC_SKIP && f.allocations==0 && f.seeks==0);
      } else {
        assert(status==GBA_SD_PREALLOC_FAILED);
        assert(f.allocations==(mode==8 ? 0U : 1U));
        assert(f.seeks==(mode>=11 ? 1U : 0U));
      }
      ++cases;
    }
    unsigned emitted=0;
    const uint32_t unit=total/20 ? total/20 : 1;
    for (uint32_t done=512; done<=total; done+=512) {
      const bool due=gbaSdProgressDue(done,total);
      assert(due==(!(done%16384) || done==total));
      if (due) {
        const unsigned next=done==total ? 20U : unsigned(done/unit);
        assert(next>=emitted && next<=20);
        emitted=next;
      }
      ++cases;
    }
    assert(emitted==20);
  }
  std::printf("PASS: %u preallocation and progress cases\n",cases);
}
