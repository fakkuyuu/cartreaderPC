// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/WsPcRom.h"
#include "../../Cart_Reader/PcRetrySpan.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
#include <vector>

static uint8_t sourceByte(uint32_t physical, unsigned revision) {
  uint32_t n = physical * 2654435761UL;
  n ^= n >> 13;
  return uint8_t(n + revision * 37U);
}

static uint16_t referenceSum(const std::vector<uint8_t>& image, bool witch) {
  uint16_t sum = 0;
  const size_t first = witch ? image.size() - 131072 : 0;
  for (size_t i = first; i < image.size() - 2; ++i) sum += image[i];
  return sum;
}

static void exercise(uint32_t size, uint32_t windowBytes, bool witch) {
  // Extra canaries prove that the borrowed-buffer table stays within 256 B.
  std::array<uint8_t, WsPcRomChecksum::storageBytes + 2> storage;
  storage.fill(0xa5);
  WsPcRomChecksum checksum;
  checksum.reset(storage.data() + 1);
  std::vector<uint8_t> accepted(size);
  std::mt19937 random(size + windowBytes + witch);
  uint8_t selectedBank = 0;
  uint16_t busAddress = 0;
  uint32_t writeOffset = 0;
  unsigned revision = 0;
  unsigned reads = 0;
  auto begin = [&](uint32_t offset) {
    checksum.begin(offset, size, witch);
    selectedBank = wsPcRomBankForOffset(size, offset);
    busAddress = uint16_t(offset);
    writeOffset = offset;
    assert(uint32_t(selectedBank) * 65536UL + busAddress ==
           16777216UL - size + offset);
  };
  auto read = [&](uint8_t* out) {
    const uint32_t physical = uint32_t(selectedBank) * 65536UL + busAddress;
    out[0] = sourceByte(physical, revision);
    out[1] = sourceByte(physical + 1, revision);
    busAddress += 2;
    checksum.addWord(out[0], out[1]);
    ++reads;
  };
  auto emit = [&](uint8_t byte) { accepted[writeOffset++] = byte; };
  auto frame = [&](uint32_t offset) {
    reads = 0;
    pcLegacyRetryPayload(offset / 512, 512, begin, read, emit);
    assert(reads == 256);
    assert(writeOffset == offset + 512);
  };

  for (uint32_t first = 0; first < size; first += windowBytes) {
    const uint32_t end = std::min(size, first + windowBytes);
    checksum.roundStarted(0);
    revision = 0;
    for (uint32_t offset = first; offset < end; offset += 512) frame(offset);
    // Resend the first/last/random frames in arbitrary order. Change their
    // contents, including the final checksum bytes, so counting round zero
    // or adding retries twice cannot accidentally pass this test.
    for (uint8_t round = 1; round <= 3; ++round) {
      checksum.roundStarted(round);
      revision = round;
      std::array<uint32_t, 3> offsets = {
          first, end - 512,
          first + uint32_t(random() % ((end - first) / 512)) * 512};
      std::shuffle(offsets.begin(), offsets.end(), random);
      for (uint32_t offset : offsets) frame(offset);
    }
  }
  checksum.finish();
  const uint16_t expected = referenceSum(accepted, witch);
  assert(checksum.value() == expected);
  checksum.finish();
  assert(checksum.value() == expected);  // A second finish commits nothing.
  assert(storage.front() == 0xa5 && storage.back() == 0xa5);

  // A refused transfer begins no frame, and must leave no stale pending sum.
  checksum.reset(storage.data() + 1);
  checksum.finish();
  assert(checksum.value() == 0);
}

int main() {
  assert(!wsPcRomSizeSupported(0));
  assert(!wsPcRomSizeSupported(131072));
  assert(!wsPcRomSizeSupported(262145));
  assert(!wsPcRomSizeSupported(33554432));
  unsigned scenarios = 0;
  for (uint32_t size = 262144; size <= 16777216; size *= 2) {
    assert(wsPcRomSizeSupported(size));
    for (uint32_t offset = 0; offset < size; offset += 512) {
      const uint32_t expectedBank = 256 - size / 65536 + offset / 65536;
      assert(wsPcRomBankForOffset(size, offset) == expectedBank);
    }
    for (uint32_t window : {8192U, 65536U}) {
      for (bool witch : {false, true}) {
        exercise(size, window, witch);
        ++scenarios;
      }
    }
  }
  std::printf("WS PC mapper and retry checksum: %u scenarios passed\n", scenarios);
}
