// SPDX-License-Identifier: GPL-3.0-or-later
// Host test: g++ -std=c++11 -Wall -Wextra -Werror tests/test_gba_sd_fastcrc.cpp -o /tmp/gba-fastcrc && /tmp/gba-fastcrc
#include "../Cart_Reader/GbaSdFastCrc.h"
#include <assert.h>
#include <vector>
#include <stdio.h>

struct File {
  std::vector<uint8_t> data;
  size_t limit = 512;
  bool error = false, syncOK = true, closeOK = true;
  unsigned syncCalls = 0, closeCalls = 0;
  uint32_t position = 0;
  size_t write(const uint8_t* p, size_t n) {
    if (n > limit) n = limit;
    data.insert(data.end(), p, p + n);
    position += n;
    return n;
  }
  bool getWriteError() const { return error; }
  uint32_t curPosition() const { return position; }
  size_t fileSize() const { return data.size(); }
  bool sync() { ++syncCalls; return syncOK; }
  bool close() { ++closeCalls; return closeOK; }
};

static uint32_t crc(const uint8_t* p, size_t n, uint32_t raw) {
  while (n--) {
    raw ^= *p++;
    for (unsigned b = 0; b < 8; ++b)
      raw = (raw >> 1) ^ ((raw & 1) ? 0xedb88320UL : 0);
  }
  return raw;
}
static uint32_t update(const uint8_t* p, uint32_t raw) {
  return crc(p, 512, raw);
}

int main() {
  unsigned cases = 0;
  for (unsigned count : {1U, 2U, 17U}) {
    for (unsigned seed = 0; seed < 16; ++seed) {
      for (bool pad : {false, true}) {
        File f; GbaSdFastCrcState state;
        uint8_t data[512];
        const uint32_t total = count * 512;
        std::vector<uint8_t> expected;
        for (uint32_t address = 0; address < total; address += 512) {
          for (unsigned i = 0; i < 512; ++i)
            data[i] = uint8_t((address / 512) * 29 + i * 13 + seed);
          expected.insert(expected.end(), data, data + 512);
          if (pad && address + 512 == total)
            memset(expected.data() + expected.size() - 256, data[255], 256);
          assert(state.write(f, data, address, total, pad, update));
        }
        assert(f.data == expected);
        assert(state.raw == crc(expected.data(), expected.size(), 0xffffffffUL));
        assert(state.closeComplete(f, total));
        assert(f.syncCalls == 1 && f.closeCalls == 1);
        ++cases;
      }
    }
  }
  for (unsigned fault = 0; fault < 8; ++fault) {
    File f; GbaSdFastCrcState state; uint8_t data[512] = {};
    if (fault == 0) { f.limit = 511; assert(!state.write(f, data, 0, 512, false, update)); }
    else if (fault == 1) { f.error = true; assert(!state.write(f, data, 0, 512, false, update)); }
    else if (fault == 2) { assert(!state.write(f, data, 512, 1024, false, update)); }
    else if (fault == 3) { assert(!state.write(f, data, 0, 513, false, update)); }
    else {
      assert(state.write(f, data, 0, 512, false, update));
      if (fault == 4) f.syncOK = false;
      if (fault == 5) f.closeOK = false;
      if (fault == 6) f.error = true;
      if (fault == 7) --f.position;
    }
    if (fault < 4) assert(state.bytes == 0 && state.raw == 0xffffffffUL);
    assert(!state.closeComplete(f, 512));
    assert(f.syncCalls == 1 && f.closeCalls == 1);
    ++cases;
  }
  {
    File f; GbaSdFastCrcState state; uint8_t data[512] = {};
    assert(state.write(f, data, 0, 512, false,
        [](const uint8_t*, uint32_t) -> uint32_t { return 0; }));
    assert(state.raw == 0 && state.closeComplete(f, 512));
    ++cases;
  }
  printf("%u GBA FASTCRC stream/failure cases passed\n", cases);
}
