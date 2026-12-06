// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Match the old scan, including its CR + one-byte skip, four-byte prefix
// consumption and end-of-file handling. No new log format or range.
class SdLogLastHeader {
  uint32_t position = 0, last = 0;
  uint8_t state = 0; // 0..3 prefix, 4 body, 5 skip after CR
  bool match = true;
 public:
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
    for (size_t i=0; i<count; ++i) scan.feed(buffer[i]);
    length -= count;
  }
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
