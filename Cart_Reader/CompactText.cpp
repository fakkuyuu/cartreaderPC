#include "CompactText.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>

int formatText_P(char* out, size_t capacity, const char* format, ...) {
  va_list args;
  va_start(args, format);
  size_t length = 0;
  const auto put = [&](char c) {
    if (length + 1 < capacity) out[length] = c;
    ++length;
  };

  while (char c = pgm_read_byte(format++)) {
    if (c != '%') {
      put(c);
      continue;
    }
    c = pgm_read_byte(format++);
    if (c == 'c') {
      put(static_cast<char>(va_arg(args, int)));
      continue;
    }
    const char* text;
    char digits[6];  // 16-bit magnitude plus terminator
    if (c == 's') {
      text = va_arg(args, const char*);
    } else {
      int width = 0;
      if (c == '0') {
        width = pgm_read_byte(format++) - '0';
        c = pgm_read_byte(format++);
      }
      unsigned value;
      if (c == 'd') {
        const int n = va_arg(args, int);
        value = n;
        if (n < 0) {
          put('-');
          --width;
          value = 0U - value;
        }
      } else {
        value = va_arg(args, unsigned);
      }
      utoa(value, digits, c == 'x' || c == 'X' ? 16 : 10);
      if (c == 'X') strupr(digits);
      for (int i = strlen(digits); i < width; ++i) put('0');
      text = digits;
    }
    while (*text) put(*text++);
  }
  va_end(args);
  if (capacity) out[length < capacity ? length : capacity - 1] = 0;
  return length;
}
