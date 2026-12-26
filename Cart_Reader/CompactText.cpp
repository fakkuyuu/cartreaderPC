#include "CompactText.h"
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>

int formatText_P(char* out, size_t capacity, const char* format, ...) {
  va_list args;
  va_start(args, format);
  // Stop advancing the cursor at the terminator, but keep counting the
  // complete result. A leading %s may point at the output buffer itself.
  struct Output {
    char* out;
    char* end;
    size_t length;
    __attribute__((always_inline)) void operator()(char value) {
      if (out != end) *out++ = value;
      ++length;
    }
  } put = {out, capacity ? out + capacity - 1 : out, 0};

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
      int8_t width = 0;  // Single digit, possibly decremented for a minus sign.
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
      for (int8_t i = strlen(digits); i < width; ++i) put('0');
      text = digits;
    }
    while (*text) put(*text++);
  }
  va_end(args);
  if (capacity) *put.out = 0;
  return put.length;
}
