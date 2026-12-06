// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

struct SdCrcReadResult {
  uint32_t crc, bytes, readUs, crcUs;
  bool complete;
};

// Read exactly the expected remaining bytes, including a final EOF check.
// Keep the CRC algorithm injectable; only timing and completeness are new.
// Timing is disabled for offline use, with no micros() calls in that path.
struct SdCrcNoPrepare {
  void operator()(uint8_t*, size_t, uint32_t) const {}
};

template <class File, class Update, class Clock, class Prepare = SdCrcNoPrepare>
static SdCrcReadResult readSdCrc32(File& file, uint8_t* buffer, size_t chunk,
    uint32_t expected, bool profile, Update update, Clock now, Prepare prepare = Prepare()) {
  SdCrcReadResult result = {0xffffffffUL, 0, 0, 0, false};
  for (;;) {
    prepare(buffer, chunk, result.crc);
    const uint32_t started = profile ? now() : 0;
    const int count = file.read(buffer, chunk);
    const uint32_t afterRead = profile ? now() : 0;
    if (profile) result.readUs += afterRead - started;
    if (count < 0 || size_t(count) > chunk || uint32_t(count) > expected - result.bytes)
      break;
    if (!count) {
      result.complete = result.bytes == expected;
      break;
    }
    result.crc = update(buffer, size_t(count), result.crc);
    if (profile) result.crcUs += now() - afterRead;
    result.bytes += uint32_t(count);
  }
  result.crc = ~result.crc;
  return result;
}
