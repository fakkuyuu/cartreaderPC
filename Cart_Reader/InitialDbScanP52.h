#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// Only canonical, complete CRLF records can be skipped. The existing
// machine-specific parser still reads the selected record.
enum InitialDbModeP52 : uint8_t { P52_SNES, P52_GBA, P52_NES };

static inline uint8_t initialDbUpperP52(uint8_t c) {
  return c >= 'a' && c <= 'f' ? c - ('a' - 'A') : c;
}
static inline bool initialDbHexP52(uint8_t c) {
  c = initialDbUpperP52(c);
  return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F');
}
static inline bool initialDbDigitP52(uint8_t c) {
  return c >= '0' && c <= '9';
}

// File is the existing FsFile interface (or a host test double).
// For NES a miss replays the last record to retain the legacy iNES_HEADER
// side effect. All uncertain formats and read/seek errors rewind to zero.
template <class File>
static void seekInitialDbP52(File& file, uint8_t* buffer, size_t capacity,
                            InitialDbModeP52 mode, const char* key,
                            const char* second) {
  if (!capacity || file.curPosition() != 0 || !key) return;
  if (strlen(key) != (mode == P52_NES ? 8 : 4) ||
      (mode == P52_SNES && (!second || strlen(second) != 8)) ||
      (mode == P52_NES && second && strlen(second) != 8)) return;

  uint32_t pos = 0, record = 0, lastRecord = 0;
  uint8_t line = 0, col = 0;
  bool cr = false, match = true, match2 = second != nullptr;
  for (;;) {
    const int count = file.read(buffer, capacity);
    if (count <= 0) {
      if (count == 0 && line == 0 && !cr && pos == record) {
        if (mode != P52_NES || !pos || file.seekSet(lastRecord)) return;
      }
      break;
    }
    for (int i = 0; i < count; ++i, ++pos) {
      const uint8_t c = buffer[i];
      if (cr) {
        if (c != '\n') goto fallback;
        cr = false;
        if (++line == 3) {
          // Validate the entire record, not just its key prefix.
          if (match || (mode == P52_NES && match2)) {
            if (file.seekSet(record)) return;
            goto fallback;
          }
          lastRecord = record;
          record = pos + 1;
          line = 0;
          match = true;
          match2 = second != nullptr;
        }
        col = 0;
      } else if (c == '\r') {
        if (line == 1 && ((mode == P52_SNES && col != 29) ||
                          (mode == P52_GBA && col < 17) ||
                          (mode == P52_NES && col != 50))) goto fallback;
        cr = true;
      } else if (c == '\n' || line == 2) {
        goto fallback;
      } else if (line == 1) {
        if (col < 8) {
          if (!initialDbHexP52(c)) goto fallback;
        } else if (col == 8) {
          if (c != ',') goto fallback;
        } else if (mode == P52_NES) {
          if (col == 17) {
            if (c != ',') goto fallback;
          } else {
            if (col >= 50 || !initialDbHexP52(c)) goto fallback;
            if (col < 17) {
              const uint8_t upper = initialDbUpperP52(c);
              if (upper != initialDbUpperP52(key[col - 9])) match = false;
              if (match2 && upper != initialDbUpperP52(second[col - 9])) match2 = false;
            }
          }
        } else if (col < 13) {
          if (mode == P52_SNES ? !initialDbHexP52(c) :
                                (c < 0x20 || c > 0x7e || c == ',')) goto fallback;
          if (c != uint8_t(key[col - 9])) match = false;
        } else if (col == 13) {
          if (c != ',') goto fallback;
        } else if (mode == P52_SNES) {
          if (col < 22) {
            if (!initialDbHexP52(c)) goto fallback;
            if (c != uint8_t(second[col - 14])) match = false;
          } else if (col == 22 || col == 25) {
            if (c != ',') goto fallback;
          } else if (col >= 29 || !initialDbDigitP52(c)) goto fallback;
        } else if (col < 16) {
          if (!initialDbDigitP52(c)) goto fallback;
        } else if (col == 16) {
          if (c != ',') goto fallback;
        } else if (!c) goto fallback;
        if (col == 255) goto fallback;
        ++col;
      }
    }
  }
fallback:
  file.seekSet(0);
}
