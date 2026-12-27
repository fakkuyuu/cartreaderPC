// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// R37. Keep the original PROGMEM pointer lists on small builds and on
// other compilers. Only fixed lists copied to menuOptions use this codec.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && \
    (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3 && \
    (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_NES) + defined(ENABLE_SMS) + \
     defined(ENABLE_MD) + defined(ENABLE_MSX) + defined(ENABLE_SNES)) >= 4

extern char menuOptions[7][20];
uint8_t chooseMenuOption(const __FlashStringHelper*, uint8_t);

namespace PackedMenu {
// Values 0..31 select a phrase. The high bit ends a row. Other low
// seven-bit values are printable characters. Never buffer a whole menu.
static constexpr char phrases[] PROGMEM =
  "Read \0Reset\0Write \0Flash\0Save\0Game\0ROM\0 Repro\0"
  " KB\0Controller\0Memory\0Mapping\0MB\0 Mbits / \0art\0Blankcheck\0"
  "Force \0Back\0 Retro\0RAM\0GB \0 Menu\0t \0in\0"
  "HuCARD\0Device\0CFI\0er\0te\0ridge\0ize\0Refresh C";
constexpr unsigned offset(unsigned i, unsigned at = 0) {
  return i ? offset(i-1, at + __builtin_strlen(phrases + at) + 1) : at;
}
template<unsigned... I> struct Indices {};
template<unsigned N> using Range = Indices<__integer_pack(N)...>;
template<unsigned N> struct Bytes { uint8_t data[N]; };
template<unsigned... I> constexpr Bytes<sizeof...(I)> offsets(Indices<I...>) {
  return {{uint8_t(offset(I))...}};
}
static_assert(sizeof(phrases) < 256, "Menu phrase offsets must fit in one byte");
static constexpr auto positions PROGMEM = offsets(Range<32>());

// strlcpy_P previously copied at most 19 characters. Apply that limit
// before encoding so a final match cannot cross the end of the buffer.
constexpr unsigned width(uint8_t code) {
  return code < 32 ? __builtin_strlen(phrases + positions.data[code]) : 1;
}
constexpr uint8_t match(const char* p, unsigned room, uint8_t code = 0) {
  return code == 32 ? uint8_t(*p) :
         width(code) <= room && !__builtin_strncmp(p, phrases + positions.data[code], width(code))
           ? code : match(p, room, code+1);
}
constexpr unsigned columns = sizeof(menuOptions[0]) - 1;
constexpr uint8_t scan(const char* p, unsigned i) {
  return i < __builtin_strlen(p) ? match(p+i, columns-i) : 0xff;
}
template<unsigned... I> constexpr Bytes<sizeof...(I)> tokenize(const char* const* rows, Indices<I...>) {
  return {{scan(rows[I / columns], I % columns)...}};
}
constexpr bool endOfRow(const uint8_t* p, unsigned i) {
  return i % columns + width(p[i]) == columns || p[i + width(p[i])] == 0xff;
}
constexpr unsigned next(const uint8_t* p, unsigned i) {
  return endOfRow(p, i) ? (i / columns + 1) * columns : i + width(p[i]);
}
constexpr unsigned count(const uint8_t* p, unsigned n, unsigned i = 0) {
  return i == n ? 0 : 1 + count(p, n, next(p, i));
}
constexpr uint8_t at(const uint8_t* p, unsigned k, unsigned i = 0) {
  return k ? at(p, k-1, next(p, i)) : p[i] | (endOfRow(p, i) ? 0x80 : 0);
}
template<unsigned... I> constexpr Bytes<sizeof...(I)> pack(const uint8_t* p, Indices<I...>) {
  return {{at(p, I)...}};
}
constexpr bool validText(const char* p) {
  return !*p || (*p >= 32 && *p <= 126 && validText(p+1));
}
constexpr bool valid(const char* const* rows, unsigned n) {
  return !n || (**rows && validText(*rows) && valid(rows+1, n-1));
}
}  // namespace PackedMenu

#define MENU_TABLE(name, ...) \
  static constexpr const char* name##Rows[] = { __VA_ARGS__ }; \
  static constexpr unsigned name##Count = sizeof(name##Rows)/sizeof(*name##Rows); \
  static_assert(PackedMenu::valid(name##Rows, name##Count), "Nonempty ASCII menu rows required"); \
  static constexpr auto name##Tokens = PackedMenu::tokenize(name##Rows, \
      PackedMenu::Range<name##Count * PackedMenu::columns>()); \
  static constexpr auto name##Packed PROGMEM = PackedMenu::pack(name##Tokens.data, \
      PackedMenu::Range<PackedMenu::count(name##Tokens.data, sizeof(name##Tokens.data))>()); \
  static constexpr const uint8_t* name = name##Packed.data

static void convertPgm(const uint8_t* p, uint8_t rows) {
  for (uint8_t i = 0; i < rows; ++i) {
    char* out = menuOptions[i];
    uint8_t token;
    do {
      token = pgm_read_byte(p++);
      uint8_t code = token & 0x7f;
      if (code < 32) {
        const char* text = PackedMenu::phrases + pgm_read_byte(PackedMenu::positions.data + code);
        while (char c = pgm_read_byte(text++)) *out++ = c;
      } else {
        *out++ = code;
      }
    } while (!(token & 0x80));
    *out = 0;
  }
}
static uint8_t chooseFlashMenuOption(const __FlashStringHelper* title, const uint8_t* options, uint8_t count) {
  convertPgm(options, count);
  return chooseMenuOption(title, count);
}

#else
#define MENU_TABLE(name, ...) static const char* const name[] PROGMEM = { __VA_ARGS__ }
#endif
