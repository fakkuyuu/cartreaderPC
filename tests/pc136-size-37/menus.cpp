// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>

#define PROGMEM
#define pgm_read_byte(p) (*(p))
#include "SharedFlashText.h"

class __FlashStringHelper {};
char menuOptions[7][20];
static const __FlashStringHelper title{};
uint8_t chooseMenuOption(const __FlashStringHelper* question, uint8_t rows) {
  assert(question == &title);
  return rows;
}

// Model the R36 pointer-list path, including trailing bytes that strlcpy_P
// never touches. The compact overload should produce an identical buffer.
static uint8_t chooseFlashMenuOption(const __FlashStringHelper* question, const char* const* items, uint8_t n) {
  for (int i = 0; i < n; ++i)
    snprintf(menuOptions[i], sizeof(menuOptions[i]), "%s", items[i]);
  return chooseMenuOption(question, n);
}

#undef __GNUC__
#undef __GNUC_MINOR__
#define __GNUC__ 15
#define __GNUC_MINOR__ 2
#define __AVR_ATmega2560__
#define PC_MENU
#define PC_DUAL_STORAGE
#define SPI_DRIVER_SELECT 3
#define ENABLE_GBX
#define ENABLE_N64
#define ENABLE_MD
#ifndef SMALL
#define ENABLE_SNES
#endif
#include "CompactMenus.h"

static unsigned checks;
template<class Options, unsigned N>
static void compare(Options items, const char* const (&original)[N]) {
  static_assert(N <= 7, "menu has too many rows");
  for (unsigned n = 0; n <= N; ++n) {
    char saved[7][20];
    memset(menuOptions, 0x55, sizeof(menuOptions));
    assert(chooseFlashMenuOption(&title, original, n) == n);
    memcpy(saved, menuOptions, sizeof(saved));
    memset(menuOptions, 0x55, sizeof(menuOptions));
    assert(chooseFlashMenuOption(&title, items, n) == n);
    assert(!memcmp(saved, menuOptions, sizeof(saved)));
    ++checks;
  }
}

int main() {
  #include "lists.inc"
  MENU_TABLE(edges, "R", "Reset", "Read Write Flash", "1234567890123456789",
             "123456789012345678Reset", "12345678901234Reset", "01234567890123456789");
  const char* const expected[] = {"R", "Reset", "Read Write Flash", "1234567890123456789",
                                "123456789012345678Reset", "12345678901234Reset", "01234567890123456789"};
  compare(edges, expected);
  printf("PASS %u menu and partial-menu comparisons\n", checks);
}
