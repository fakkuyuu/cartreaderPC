// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdint>
#ifdef MOCK_AVR
#define __AVR_ATmega2560__
#undef __GNUC__
#undef __GNUC_MINOR__
#define __GNUC__ 15
#define __GNUC_MINOR__ 2
#define HW3
#define PC_MENU
#define PC_DUAL_STORAGE
#define SPI_DRIVER_SELECT 3
#endif
#include "CompactState.h"

unsigned long cartSize, sramSize, fileSize, writeErrors;
static int calls;
static unsigned long value(unsigned long v) {
  ++calls;
  return v;
}

int main() {
  const uint32_t samples[] = {0,1,255,256,65535,65536,0xffffff,0x1000000,0x7fffffff,0x80000000,0xffffffff};
  for (uint32_t n : samples) {
    calls = 0;
    fileSize = n ^ 0x12345678UL;
    writeErrors = n ^ 0xffffffffUL;
    WRITE_STATE32(cartSize, value(n));
    WRITE_STATE32(sramSize, value(READ_STATE32(cartSize) ^ 0xaaaaaaaaUL));
    assert(calls == 2 && cartSize == n && sramSize == (n ^ 0xaaaaaaaaUL));
    assert(READ_STATE32(fileSize) == (n ^ 0x12345678UL));
    assert(READ_STATE32(writeErrors) == (n ^ 0xffffffffUL));
    WRITE_STATE32(cartSize, uint32_t(READ_STATE32(cartSize)+1));
    assert(READ_STATE32(cartSize) == uint32_t(n+1));
    assert(READ_STATE32(sramSize) == (n ^ 0xaaaaaaaaUL));
    cartSize = 123;
    assert(READ_STATE32(cartSize) == 123);
  }
#if !defined(MOCK_AVR) || defined(PC136_DISABLE_AUTO_OPTIMIZE)
  // Only the original direct expressions can accept an automatic local.
  unsigned long local = 3;
  WRITE_STATE32(local, READ_STATE32(local)+1);
  assert(local == 4);
#endif
}
