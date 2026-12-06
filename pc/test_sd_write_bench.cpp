// Host-only fault-injection test for the exact firmware benchmark algorithm.
#include "SdWriteBench.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static uint32_t ticks;
struct Volume {
  std::vector<uint8_t> data;
  bool exists = false;
  bool failRemove = false;
  unsigned removes = 0;
  bool remove(const char*) {
    ++removes;
    if (failRemove || !exists) return false;
    exists = false; data.clear(); return true;
  }
};
struct File {
  Volume* vol = nullptr;
  size_t pos = 0;
  bool failPre = false, failSeek = false, shortWrite = false, failSync = false;
  bool writeError = false, failClose = false, failRead = false, corrupt = false;
  bool badSize = false, failReadOpen = false, openState = false;
  bool open(Volume* v, const char*, uint8_t flags) {
    vol = v; pos = 0;
    if (flags == 1) {
      if (v->exists) return false;
      v->exists = true;
    } else {
      if (!v->exists || failReadOpen) return false;
      if (corrupt) v->data[513] ^= 1;
      if (badSize) v->data.push_back(0);
    }
    openState = true;
    return true;
  }
  bool preAllocate(uint32_t n) {
    if (failPre) return false;
    vol->data.resize(n); return true;
  }
  bool seekSet(uint32_t p) { if (failSeek) return false; pos = p; return true; }
  size_t write(const uint8_t* data, size_t n) {
    assert(openState);
    ticks += 100;
    if (shortWrite) --n;
    if (pos + n > vol->data.size()) vol->data.resize(pos+n);
    memcpy(vol->data.data()+pos, data, n); pos += n; return n;
  }
  bool sync() { ticks += 10; return !failSync; }
  bool getWriteError() { return writeError; }
  bool close() { ticks += 10; openState = false; return !failClose; }
  uint32_t fileSize() { return vol->data.size(); }
  int read(uint8_t* dst, size_t n) {
    if (failRead || pos+n > vol->data.size()) return -1;
    memcpy(dst, vol->data.data()+pos, n); pos += n; ticks += 20; return n;
  }
};
static SdWriteBenchResult run(File& file, Volume& volume, uint16_t chunk=1024,
                              bool pre=true, uint32_t total=8192, bool alias=false) {
  uint8_t buffer[2048], verify[512];
  ticks = 0xffffff00UL; // cross the micros wrap in normal tests
  return runSdWriteBench(file, volume, "/test", buffer, chunk,
                         alias ? buffer : verify, total, pre, 1, 2, [](){return ticks;});
}
int main() {
  unsigned cases=0;
  for (uint16_t chunk : {512, 1024, 2048}) {
    for (bool pre : {false, true}) {
      for (bool alias : {false, true}) {
        File f; Volume v; const auto res=run(f,v,chunk,pre,8192,alias);
        assert(res.status==SD_BENCH_OK && res.bytes==8192 && !v.exists && v.removes==1);
        assert(res.writeUs==8192U/chunk*100+20 && res.elapsedUs==res.writeUs);
        assert(res.verifyUs==8192/512*20+10);
        assert(res.readUs==8192/512*20);
        ++cases;
      }
    }
  }
  {File f; Volume v; v.exists=true; v.data={7,8,9}; auto r=run(f,v);
    assert(r.status==SD_BENCH_OPEN && v.removes==0 && v.data==std::vector<uint8_t>({7,8,9})); ++cases;}
  {File f; Volume v; auto r=run(f,v,513); assert(r.status==SD_BENCH_WRITE && !v.exists); ++cases;}
  {File f; Volume v; auto r=run(f,v,1024,true,1536); assert(r.status==SD_BENCH_WRITE && !v.exists); ++cases;}
  struct Fault { bool File::*flag; SdWriteBenchStatus status; bool kept; };
  for (const auto fault : {Fault{&File::failPre,SD_BENCH_PREALLOC,false},
                           Fault{&File::failSeek,SD_BENCH_PREALLOC,false},
                           Fault{&File::shortWrite,SD_BENCH_WRITE,false},
                           Fault{&File::failSync,SD_BENCH_WRITE,false},
                           Fault{&File::writeError,SD_BENCH_WRITE,false},
                           Fault{&File::failClose,SD_BENCH_CLOSE,true},
                           Fault{&File::failRead,SD_BENCH_VERIFY,false},
                           Fault{&File::corrupt,SD_BENCH_VERIFY,false},
                           Fault{&File::badSize,SD_BENCH_VERIFY,false},
                           Fault{&File::failReadOpen,SD_BENCH_VERIFY,false}}) {
    File f; Volume v; f.*(fault.flag)=true; auto r=run(f,v);
    assert(r.status==fault.status && v.exists==fault.kept && v.removes==(fault.kept?0U:1U)); ++cases;
  }
  {File f; Volume v; v.failRemove=true; auto r=run(f,v);
    assert(r.status==SD_BENCH_CLEANUP && v.exists); ++cases;}
  std::printf("PASS: %u SD benchmark host mock cases\n", cases);
}
