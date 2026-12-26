// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Match the old scan, including its CR + one-byte skip, four-byte prefix
// consumption and end-of-file handling. No new log format or range.
class SdLogLastHeader {
  uint32_t position = 0, last = 0;
  uint8_t state = 0; // 0..3 prefix, 4 body, 5 skip after CR
  bool match = true;
 public:
  // All invalidation paths must also discard any partial prefix or CR.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__)
  // Only cores that call save_log() read the cache. Inline other resets
  // so dead stores and the entire ten-byte cache can be eliminated.
#if defined(ENABLE_GBX) || defined(ENABLE_MD) || defined(ENABLE_N64) || defined(ENABLE_NES) || defined(ENABLE_SMS) || defined(ENABLE_SNES)
  __attribute__((noinline,noclone))
#else
  __attribute__((always_inline))
#endif
#endif
  void reset() { *this = SdLogLastHeader(); }

  void feed(uint8_t value) {
    ++position;
    if (state == 5) {
      if (match) last = position;
      state = 0; match = true;
    } else if (state == 4) {
      if (value == '\r') state = 5;
    } else if (!state && value == '\r') {
      match = false; state = 5;
    } else {
      const uint8_t expected = state == 0 ? 'O' : state == 1 ? 'S' : state == 2 ? 'C' : 'R';
      match = match && value == expected;
      ++state;
    }
  }
  // The old parser ignores body bytes until CR. Scan that run in one call,
  // preserving prefix consumption, cross-block CR state and EOF behavior.
  void feedBlock(const uint8_t* data, size_t length) {
    while (length) {
      if (state != 4) {
        feed(*data++);
        --length;
        continue;
      }
      const uint8_t* cr = static_cast<const uint8_t*>(memchr(data, '\r', length));
      const size_t used = cr ? size_t(cr - data) + 1 : length;
      position += used;
      data += used;
      length -= used;
      if (cr) state = 5;
    }
  }
  uint32_t scannedBytes() const { return position; }
  uint32_t copyStart() const {
    const uint32_t end = (state >= 4 && match) ? position : last;
    return end >= 16 ? end - 16 : 0;
  }
};

template<class File>
static bool sdLogFindStart(File& file, uint8_t* buffer, uint32_t length, uint32_t& start) {
  if (!file.seekSet(0)) return false;
  SdLogLastHeader scan;
  while (length) {
    const size_t count = length < 512 ? size_t(length) : 512;
    if (file.read(buffer, count) != int(count)) return false;
    scan.feedBlock(buffer, count);
    length -= count;
  }
  start = scan.copyStart();
  return true;
}

// Resume exactly at the previous EOF, including partial prefix/CR state.
// Only valid for the same open append-only file; the owner resets on reopen.
template<class File>
static bool sdLogFindStartCached(File& file, uint8_t* buffer, uint32_t length,
    uint32_t& start, SdLogLastHeader& cache, uint32_t& scanned) {
  if (length < cache.scannedBytes()) cache.reset();
  SdLogLastHeader scan = cache;
  const uint32_t offset = scan.scannedBytes();
  scanned = length - offset;
  if (!file.seekSet(offset)) {
    cache.reset();
    return false;
  }
  uint32_t remaining = scanned;
  while (remaining) {
    const size_t count = remaining < 512 ? size_t(remaining) : 512;
    if (file.read(buffer, count) != int(count)) {
      cache.reset();
      return false;
    }
    scan.feedBlock(buffer, count);
    remaining -= count;
  }
  cache = scan;
  start = scan.copyStart();
  return true;
}

template<class In, class Out>
static bool sdLogCopy(In& input, Out& output, uint8_t* buffer, uint32_t start, uint32_t length) {
  if (start > length || !input.seekSet(start)) return false;
  length -= start;
  while (length) {
    const size_t count = length < 512 ? size_t(length) : 512;
    if (input.read(buffer, count) != int(count) || output.write(buffer, count) != count)
      return false;
    length -= count;
  }
  return output.sync();
}
