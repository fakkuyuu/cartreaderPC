// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Phase-41 block scan adapted to native SdFat. Keep the first record
// and leave the existing parser responsible for verification and metadata.
// The SNES header lookup additionally checks the canonical CSV layout.
// Return false only when recovery to the original position fails.
template<class File>
static bool seekSdDbRecordFast(File& file, uint8_t* buffer, size_t capacity,
                              uint8_t start, const char* key) {
  const size_t length = strlen(key);
  const bool snesHeader = start == 8 && length == 15;
  if (file.curPosition() != 0 || file.fileSize() > UINT32_MAX ||
      !(snesHeader || (start == 0 && length == 8)) || !capacity)
    return true;
  const uint8_t end = uint8_t(start + length);
  const uint8_t limit = snesHeader ? 29 : end;
  uint32_t pos = 0, record = 0;
  uint8_t line = 0, column = 0;
  bool matched = true, cr = false, candidate = false;
  for (;;) {
    const int count = file.read(buffer, capacity);
    if (count <= 0) {
      if (count == 0 && line == 0 && !cr && pos == record) return true;
      break;
    }
    if (size_t(count) > capacity) break;
    for (int i = 0; i < count; ++i, ++pos) {
      const uint8_t ch = buffer[i];
      if (cr) {
        if (ch != '\n') goto fallback;
        cr = false;
        if (++line == 3) {
          if (candidate) {
            if (file.seekSet(record)) return true;
            goto fallback;
          }
          line = 0;
          record = pos + 1;
          candidate = false;
        }
        column = 0;
        matched = true;
      } else if (ch == '\r') {
        if (line == 1) {
          if (column < end || (snesHeader && column != limit))
            goto fallback;
          candidate = matched;
        }
        cr = true;
      } else if (ch == '\n' || line == 2) {
        goto fallback;
      } else if (line == 1) {
        if (snesHeader) {
          if (column >= limit) goto fallback;
          const bool comma = column == 8 || column == 13 ||
                             column == 22 || column == 25;
          if ((ch == ',') != comma) goto fallback;
        }
        if (column >= start && column < end && ch != uint8_t(key[column - start]))
          matched = false;
        if (column < limit) ++column;
      }
    }
  }
fallback:
  return file.seekSet(0);
}
