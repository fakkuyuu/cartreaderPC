// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

// One editable text file, with a fixed-width, sorted index prefix.
// All offsets in index entries are relative to the original record body.
// No heap, no whole-file scan and no use of the shared ROM buffer.
enum TextDbStateP55 : uint8_t { TXTDB_LEGACY, TXTDB_VALID, TXTDB_BROKEN };
struct TextDbIndexP55 {
  uint32_t primary, secondary, start, bytes, last;
  static bool hex8(const char* p, uint32_t& value) {
    value = 0;
    for (uint8_t i = 0; i < 8; ++i) {
      uint8_t d = uint8_t(p[i] - '0');
      if (d > 9) {
        d = uint8_t(p[i] - 'A');
        if (d > 5) return false;
        d += 10;
      }
      value = (value << 4) | d;
    }
    return true;
  }
  template<class File>
  TextDbStateP55 read(File& f) {
    const uint32_t saved = f.curPosition();
    char h[64];
    if (!f.seekSet(0)) return TXTDB_BROKEN;
    const int n = f.read(h, sizeof(h));
    if (!f.seekSet(saved) || n < 0) return TXTDB_BROKEN;
    // The format identifier must not consume static SRAM on the Mega.
#ifdef __AVR__
    if (n < 8 || memcmp_P(h, PSTR("OSCRIDX1"), 8)) return TXTDB_LEGACY;
#else
    if (n < 8 || memcmp(h, "OSCRIDX1", 8)) return TXTDB_LEGACY;
#endif
    if (n != int(sizeof(h)) || h[8] != ',' || h[17] != ',' ||
        h[26] != ',' || h[35] != ',' || h[62] != '\r' || h[63] != '\n' ||
        !hex8(h+9, primary) || !hex8(h+18, secondary) ||
        !hex8(h+27, bytes) || !hex8(h+36, last))
      return TXTDB_BROKEN;
    const uint32_t size = f.fileSize();
    if (size < 64 || !primary || !bytes || last >= bytes) return TXTDB_BROKEN;
    const uint32_t maxRows = (size - 64) >> 5;
    if (primary > maxRows || secondary > maxRows - primary) return TXTDB_BROKEN;
    start = 64UL + ((primary + secondary) << 5);
    return size - start == bytes ? TXTDB_VALID : TXTDB_BROKEN;
  }
  // 1 = found, 0 = absent, -1 = malformed or I/O failure.
  template<class File>
  int8_t find(File& f, bool secondIndex, const char* key,
              uint32_t& pos, bool& unique) const {
    const size_t len = strlen(key);
    if (!len || len > 12) return -1;
    char needle[12];
    memset(needle, ' ', sizeof(needle));
    memcpy(needle, key, len);
    const uint32_t first = secondIndex ? primary : 0;
    uint32_t lo = 0, hi = secondIndex ? secondary : primary;
    if (!hi) return -1;
    char row[32];
    while (lo < hi) {
      const uint32_t mid = lo + ((hi - lo) >> 1);
      if (!f.seekSet(64UL + ((first + mid) << 5)) ||
          f.read(row, sizeof(row)) != int(sizeof(row)) ||
          row[12] != ',' || row[21] != ',' ||
          (row[22] != '0' && row[22] != '1') ||
          row[30] != '\r' || row[31] != '\n')
        return -1;
      const int cmp = memcmp(needle, row, sizeof(needle));
      if (cmp < 0) hi = mid;
      else if (cmp > 0) lo = mid + 1;
      else {
        if (!hex8(row+13, pos) || pos >= bytes) return -1;
        unique = row[22] == '1';
        return 1;
      }
    }
    return 0;
  }
  // Preserve the first matching record in original title order, including
  // NES's two alternative recognition keys. A normal miss lands at EOF;
  // NES replays the last record to preserve the legacy header side effect.
  template<class File>
  bool seek(File& f, bool secondIndex, const char* key, const char* alt,
            bool* unique, bool replayLast) const {
    uint32_t pos = 0, other = 0;
    bool one = false, two = false;
    const int8_t a = find(f, secondIndex, key, pos, one);
    if (a < 0) return false;
    int8_t b = 0;
    if (alt && strcmp(key, alt)) {
      b = find(f, secondIndex, alt, other, two);
      if (b < 0) return false;
      if (b && (!a || other < pos)) { pos = other; one = two; }
    }
    if (unique) *unique = (a || b) && one && !(a && b);
    return f.seekSet(start + ((a || b) ? pos : replayLast ? last : bytes));
  }
};
