// SPDX-License-Identifier: GPL-3.0-or-later
// Native mock test of the firmware's exact readback/timing loop.
#include "SdCrcReadback.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

static uint32_t ticks, clockCalls;
static uint32_t table[256];
static uint32_t reference(const uint8_t* data, size_t size, uint32_t crc) {
  for (size_t i = 0; i < size; ++i) {
    crc ^= data[i];
    for (unsigned bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
  }
  return crc;
}
static uint32_t update(const uint8_t* data, size_t size, uint32_t crc) {
  ticks += uint32_t(size) * 3;
  for (size_t i = 0; i < size; ++i)
    crc = (crc >> 8) ^ table[uint8_t(crc ^ data[i])];
  return crc;
}
struct File {
  std::vector<uint8_t> data;
  size_t pos = 0, maxRead = 512;
  int fault = 0;
  unsigned reads = 0;
  int read(uint8_t* dst, size_t count) {
    ++reads;
    ticks += 17;
    if (fault == 1 && reads == 2) return -1;
    if (fault == 2 && reads == 2) return 0;
    if (fault == 3) return int(count + 1);
    count = std::min(std::min(count, maxRead), data.size() - pos);
    if (count) memcpy(dst, data.data() + pos, count);
    pos += count;
    return int(count);
  }
};
static SdCrcReadResult run(File& f, uint32_t expected, bool profile) {
  uint8_t buffer[512];
  ticks = 0xffffff80UL;
  clockCalls = 0;
  return readSdCrc32(f, buffer, sizeof(buffer), expected, profile, update,
      []() -> uint32_t { ++clockCalls; return ticks; });
}
int main() {
  for (unsigned i = 0; i < 256; ++i) {
    const uint8_t b = uint8_t(i);
    table[i] = reference(&b, 1, 0);
  }
  unsigned cases = 0;
  for (size_t size : {0, 1, 511, 512, 513, 4096, 8195}) {
    for (size_t maxRead : {31, 512}) {
      for (bool profile : {false, true}) {
        File f; f.data.resize(size); f.maxRead = maxRead;
        for (size_t i = 0; i < size; ++i) f.data[i] = uint8_t(i * 37 + (i >> 8));
        const auto result = run(f, uint32_t(size), profile);
        assert(result.complete && result.bytes == size);
        assert(result.crc == ~reference(f.data.data(), size, 0xffffffffUL));
        assert(result.readUs == (profile ? 17 * f.reads : 0));
        assert(result.crcUs == (profile ? 3 * size : 0));
        assert(profile ? clockCalls > 0 : clockCalls == 0);
        ++cases;
      }
    }
  }
  { File f; const char* str = "123456789"; f.data.assign(str, str + 9);
    assert(run(f, 9, true).crc == 0xcbf43926UL); ++cases; }
  { File f; f.data.resize(1027, 91); f.pos = 3;
    auto r = run(f, 1024, true);
    assert(r.complete && r.bytes == 1024 && r.crc == ~reference(f.data.data()+3,1024,0xffffffffUL)); ++cases; }
  for (int fault : {1, 2, 3}) {
    File f; f.data.resize(1024, 18); f.fault = fault;
    assert(!run(f, 1024, true).complete); ++cases;
  }
  { File f; f.data.resize(511, 29); assert(!run(f, 512, true).complete); ++cases; }
  { File f; f.data.resize(513, 29); assert(!run(f, 512, true).complete); ++cases; }
  { File f; f.data.resize(512, 29); assert(!run(f, 0, true).complete); ++cases; }
  { File f; f.data.resize(512, 29); auto r = run(f, 512, true);
    f.pos = 0; f.data[100] ^= 1; auto s = run(f, 512, true);
    assert(r.complete && s.complete && r.crc != s.crc); ++cases; }
  std::printf("PASS: %u CRC32 readback host cases\n", cases);
}
