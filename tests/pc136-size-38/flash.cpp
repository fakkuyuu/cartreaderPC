// SPDX-License-Identifier: GPL-3.0-or-later
// Compare the original and candidate functions against the same simulated ports.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <vector>
using byte = uint8_t;
using word = uint16_t;
using boolean = bool;

static std::vector<uint64_t> trace;
static void record(byte kind, uint32_t address = 0, uint32_t value = 0) {
  assert(value < (1UL << 24));
  trace.push_back((uint64_t(kind) << 56) | (uint64_t(address) << 24) | value);
}

struct Port {
  byte id, value;
  operator byte() const { return value; }
  void operator=(byte x) { value = x; record(id, 0, x); }
  void operator|=(byte x) { *this = value | x; }
  void operator&=(int x) { *this = value & x; }
  void operator^=(byte x) { *this = value ^ x; }
};
static Port PORTF{1,0}, PORTK{2,0}, PORTL{3,0}, PORTH{4,0}, PORTC{5,0};
static byte mapping;
static bool byteCtrl;
static byte sample() { record(6); return 0xb6; }
#define PINC sample()
namespace oldBus {
#include "old-bus.h"
}
namespace newBus {
#include "new-bus.h"
}

static uint32_t fileSize, flashSize, sectorSize;
static word bufferSize, flashid;
static byte sdBuffer[512];
static unsigned blocks, polls, pending;
static bool opened;
#define READ_STATE32(x) (x)
static bool openFlashFile() { record(10); return opened; }
static void closeCurrentFile() { record(11); }
static void dataOut() { record(12); }
static void dataIn8() { record(13); }
static void blinkLED() { record(14); }
static void startProgressBar(uint32_t size) { record(15, size); }
static void draw_progressbar(uint32_t n, uint32_t size) { record(16, n, size); }
static void readSdBufferBlock() {
  record(17, blocks++);
  for (unsigned j = 0; j < 512; ++j) sdBuffer[j] = byte(j * 139 + blocks * 53 + (j >> 8));
}
static void writeByte_Flash(uint32_t a, byte v) {
  record(18, a, v);
  pending = polls;
}
static byte readByte_Flash(uint32_t a) {
  // D7 tracks the last programmed byte on AMD, and 'ready' on Intel/Sharp.
  const byte expected = flashid ? 0x80 : sdBuffer[a % 512];
  const byte value = pending ? (expected ^ 0x80) : expected;
  if (pending) --pending;
  record(19, a, value);
  return value;
}
static int busyCheck29F032(uint32_t a, byte v) { record(20, a, v); return a & 1; }

namespace oldWriter {
#include "old-writer.h"
}
namespace newWriter {
#include "new-writer.h"
}

static unsigned cases;
template<class F, class G> static void compare(F oldFn, G newFn) {
  auto reset = [] {
    trace.clear();
    blocks = pending = 0;
    PORTL.value = byte(0x55 ^ mapping);
    PORTH.value = byte(0xaa ^ mapping);
    PORTF.value = PORTK.value = PORTC.value = 0;
  };
  reset();
  oldFn();
  const auto expected = trace;
  reset();
  newFn();
  assert(trace == expected);
  ++cases;
}

int main() {
  // Every mapping, both byteCtrl settings and every A15..A23 combination.
  for (unsigned mode = 0; mode < 256; ++mode) {
    mapping = mode;
    for (bool ctrl : {false, true}) {
      byteCtrl = ctrl;
      for (uint32_t i = 0; i < 512; ++i) {
        const uint32_t a = (i << 15) | ((i * 73 + mode) & 0x7fff);
        compare([=]{ record(7, a, oldBus::readByte_Flash(a)); },
                [=]{ record(7, a, newBus::readByte_Flash(a)); });
        compare([=]{ oldBus::writeByte_Flash(a, byte(i)); },
                [=]{ newBus::writeByte_Flash(a, byte(i)); });
      }
    }
  }
  for (bool ok : {false, true}) for (unsigned n : {0u, 2u}) {
    opened = ok;
    polls = n;
    for (uint32_t size : {0u, 1u, 512u, 4097u, 131584u}) {
      fileSize = size;
      flashid = 0;
      compare(oldWriter::writeFlash29LV640, newWriter::writeFlash29LV640);
      compare(oldWriter::writeFlash29F800, newWriter::writeFlash29F800);
      compare([]{ oldWriter::writeFlash29GL(65536, 32); },
              []{ newWriter::writeFlash29GL(65536, 32); });
      for (word id : {0xb088, 0x8915, 0x8916, 0x8917, 0x8918, 0x8919}) {
        flashid = id;
        bufferSize = id == 0xb088 ? 256 : 32;
        sectorSize = id == 0xb088 ? 65536 : 131072;
        flashSize = size;
        compare(oldWriter::writeFlash28FXXX, newWriter::writeFlash28FXXX);
        compare(oldWriter::eraseFlash28FXXX, newWriter::eraseFlash28FXXX);
      }
    }
  }
  printf("%u identical port and programmer traces\n", cases);
}
