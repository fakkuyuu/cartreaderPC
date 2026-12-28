// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// In small builds the decoder would cost more than the message savings.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && \
    (defined(HW3) || defined(HW5)) && \
    defined(PC_MENU) && defined(PC_DUAL_STORAGE) && defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3 && \
    (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_NES) + defined(ENABLE_SMS) + \
     defined(ENABLE_MD) + defined(ENABLE_MSX) + defined(ENABLE_SNES)) >= 4

// R31. Keep messages readable at the call site. AVR GCC builds the packed
// arrays at compile time. R36 uses the non-printable symbol slots for
// recurring phrases. There is still no decoded buffer or runtime encoder.
namespace PackedUi {
struct PackedMessage;

constexpr bool startsWith(const char* text, const char* prefix) {
  return !*prefix || (*text == *prefix && startsWith(text+1, prefix+1));
}

// Symbols 1 through lastSuffix also terminate the message. Remaining
// phrases may occur anywhere. Printable ASCII keeps its original value.
constexpr uint8_t lastSuffix = 4;
static constexpr char dictionary[] PROGMEM =
  " detected\0" "...\0" ": \0" "erified OK\0" " failed\0"
  "ing\0" "lash\0" " FASTCRC \0" "artridge\0" "Writ\0"
  "Unknown \0" "Error\0" "hecksum\0" "GBA SD \0" "] [\0"
  "MX29\0" "M29\0" "FLASH\0" "ROM\0" "eader\0"
  "Type\0" " found\0" "ave\0" "RAM\0" "inished\0"
  "nvalid\0" "writ\0" "S29GL\0" "tion\0" "Verif\0"
  "ize\0";
static constexpr uint8_t offsets[] PROGMEM = {
  0, 10, 14, 17, 28, 36, 40, 45, 55, 64, 69, 78, 84, 92, 100, 104,
  109, 113, 119, 123, 129, 134, 141, 145, 149, 157, 164, 169, 175, 180, 186, 190,
};
static_assert(sizeof(dictionary) == offsets[31] + 1u, "Phrase offsets must fit in a byte");
constexpr uint8_t symbol(const char* p, uint8_t i = 1) {
  return !*p ? 0 : i == 32 ? uint8_t(*p) :
    startsWith(p, dictionary + offsets[i-1]) &&
    (i > lastSuffix || !p[offsets[i]-offsets[i-1]-1]) ? i : symbol(p, i+1);
}
constexpr uint8_t length(uint8_t c) {
  return c >= 32 ? 1 : c <= lastSuffix ? 0 : offsets[c]-offsets[c-1]-1;
}

// Only constant expressions use this table. Codes are transmitted LSB first.
struct Code { uint16_t bits; uint8_t width; };
constexpr Code codes[] = {
  {0x0009, 4}, {0x00fd, 8}, {0x0078, 7}, {0x0031, 7}, {0x05a3,11}, {0x0023, 8},
  {0x002c, 6}, {0x0068, 7}, {0x0076, 9}, {0x0105, 9}, {0x0025, 8}, {0x0054, 9},
  {0x0028, 8}, {0x03e7,10}, {0x0020, 9}, {0x00f6, 8}, {0x0176, 9}, {0x00ef, 9},
  {0x0120, 9}, {0x0044, 8}, {0x0027, 9}, {0x00e5, 9}, {0x0154, 9}, {0x0071, 8},
  {0x0127, 9}, {0x015d,10}, {0x035d,10}, {0x0085, 9}, {0x01e1,10}, {0x017d, 9},
  {0x00a0, 9}, {0x00a3, 9}, {0x0002, 3}, {0x00c4, 8}, {0x07a7,13}, {0x17a7,13},
  {0x0fa7,13}, {0x1fa7,13}, {0x01e7,13}, {0x07a0,11}, {0x01e5, 9}, {0x00e7, 9},
  {0x11e7,13}, {0x09a3,12}, {0x03a7,12}, {0x00e1, 9}, {0x0004, 7}, {0x0014, 8},
  {0x0008, 6}, {0x002d, 7}, {0x0001, 7}, {0x0063, 8}, {0x0086, 8}, {0x005d, 9},
  {0x00dd, 8}, {0x09e7,13}, {0x0061, 8}, {0x03a3,10}, {0x0067, 8}, {0x0005,11},
  {0x19e7,13}, {0x007d,10}, {0x01a7,11}, {0x05e7,13}, {0x15e7,13}, {0x006d, 7},
  {0x0024, 6}, {0x0007, 6}, {0x0000, 6}, {0x0026, 6}, {0x0034, 6}, {0x0038, 7},
  {0x00a5, 8}, {0x0021, 7}, {0x0ba7,12}, {0x00f1, 8}, {0x0060, 7}, {0x0003, 7},
  {0x003d, 7}, {0x006f, 8}, {0x001d, 7}, {0x05a7,11}, {0x000c, 6}, {0x001b, 6},
  {0x0045, 7}, {0x00a7, 9}, {0x0185, 9}, {0x0094, 8}, {0x03e1,10}, {0x0405,11},
  {0x027d,10}, {0x00d4, 8}, {0x0de7,13}, {0x0006, 8}, {0x1de7,13}, {0x0205,11},
  {0x01a0,12}, {0x000b, 5}, {0x0046, 7}, {0x000f, 6}, {0x000d, 6}, {0x000e, 4},
  {0x0043, 7}, {0x0065, 8}, {0x002f, 7}, {0x0010, 5}, {0x09a0,12}, {0x0041, 7},
  {0x003b, 6}, {0x0011, 6}, {0x001c, 5}, {0x001f, 5}, {0x0018, 6}, {0x0605,11},
  {0x0013, 5}, {0x0015, 5}, {0x0017, 5}, {0x0016, 6}, {0x01ef, 9}, {0x00e3, 8},
  {0x00a8, 8}, {0x0036, 7}, {0x05a0,12}, {0x0da0,12}, {0x03a0,12}, {0x0ba0,12},
  {0x01a3,12},
};
// Compute the symbol at each byte just once at compile time, then
// advance by its match length. Skipped positions never reach Flash.
template<unsigned... I> struct Indices {};
template<unsigned N> using Range = Indices<__integer_pack(N)...>;
template<unsigned N> struct Bytes { uint8_t data[N]; };
template<unsigned... I>
constexpr Bytes<sizeof...(I)> tokenize(const char* p, Indices<I...>) {
  return {{symbol(p+I)...}};
}
constexpr unsigned bitCount(const uint8_t* p) {
  return codes[*p].width + (length(*p) ? bitCount(p + length(*p)) : 0);
}
constexpr uint8_t octet(const uint8_t* p, unsigned skip, uint8_t need = 8) {
  return skip >= codes[*p].width
      ? octet(p + length(*p), skip-codes[*p].width, need)
      : (codes[*p].bits >> skip) |
          ((length(*p) && codes[*p].width-skip < need)
           ? octet(p + length(*p), 0, need-(codes[*p].width-skip))
              << (codes[*p].width-skip) : 0);
}

// The Flash-string println overload suppresses two log prefixes. Keep
// those strings on the original path, including longer matching prompts.
constexpr bool printable(const char* p) {
  return !*p || (*p >= ' ' && *p <= '~' && printable(p+1));
}
constexpr bool eligible(const char* p) {
  return !startsWith(p, "Press Button..") && !startsWith(p, "Select fil");
}

template<unsigned... I>
constexpr Bytes<sizeof...(I)> pack(const uint8_t* p, Indices<I...>) {
  return {{octet(p, 8*I)...}};
}
}  // namespace PackedUi

#define UI_LABEL(name, text) \
  static_assert(PackedUi::printable(text), "Packed UI requires printable ASCII"); \
  static_assert(PackedUi::eligible(text), "Use the original Flash-string log filter"); \
  static constexpr auto name##Tokens = PackedUi::tokenize(text, PackedUi::Range<__builtin_strlen(text)+1>()); \
  static constexpr auto name PROGMEM = PackedUi::pack(name##Tokens.data, \
      PackedUi::Range<(PackedUi::bitCount(name##Tokens.data)+7)/8>())
#define UI_SHARED_LABEL(name, key) UI_LABEL(name, SharedFlashText::key)
#define UI_LABEL_PTR(ptr) (reinterpret_cast<const PackedUi::PackedMessage*>(ptr))
#ifdef PC136_UI_PAGES
#include "MessagePages.h"
// Keep the single-label encoding as a fallback for new or optional messages.
// The lookup and the unused branch are eliminated at compile time.
#define UI_TEXT(text) (__extension__({ UI_LABEL(encoded, text); \
    PackedUi::select<PackedUi::lookup(text)>(UI_LABEL_PTR(&encoded)); }))
#define UI_SHARED(name) UI_TEXT(SharedFlashText::name)
namespace PackedUi {
#else
#define UI_TEXT(text) (__extension__({ UI_LABEL(encoded, text); UI_LABEL_PTR(&encoded); }))

// One array per named phrase even if it is used in more than one tab.
namespace PackedUi {
template<const char* Text> static inline __attribute__((always_inline)) const PackedMessage* shared() {
  return UI_TEXT(Text);
}
#define UI_SHARED(name) PackedUi::shared<SharedFlashText::name>()

#endif

struct Cursor {
  const uint8_t* ptr;
  uint16_t bits;
};

static inline __attribute__((always_inline)) uint8_t readSymbol(Cursor& input) {
  // Internal edges are node indices. Leaves store bit 7 and a symbol.
  static const uint8_t edges[] PROGMEM = {
    0x01, 0x2c, 0x02, 0x22, 0x03, 0x16, 0x04, 0x10, 0x05, 0xe9, 0xc4, 0x06,
    0x07, 0xcc, 0x08, 0x09, 0x8e, 0x92, 0x9e, 0x0a, 0x0b, 0x0e, 0x0c, 0x0d,
    0xe0, 0xea, 0xfa, 0xfb, 0x0f, 0xa7, 0xfc, 0xfd, 0x11, 0x14, 0xb0, 0x12,
    0x13, 0x87, 0x8c, 0xf8, 0xf0, 0x15, 0xc7, 0x82, 0x17, 0x20, 0x18, 0x1b,
    0x19, 0xc2, 0xae, 0x1a, 0x93, 0xa1, 0x1c, 0xc6, 0x1d, 0x1e, 0xaf, 0xd7,
    0x1f, 0xdb, 0x8b, 0x96, 0x21, 0xee, 0xd2, 0x86, 0xa0, 0x23, 0x24, 0xe5,
    0x25, 0x28, 0x26, 0xc5, 0x27, 0xe2, 0xdd, 0xb4, 0xf5, 0x29, 0xf9, 0x2a,
    0x2b, 0x8f, 0x88, 0x90, 0x2d, 0x53, 0x2e, 0x39, 0x2f, 0x80, 0x30, 0x36,
    0x31, 0x32, 0xb2, 0xeb, 0xc9, 0x33, 0xb8, 0x34, 0xad, 0x35, 0x9c, 0xd8,
    0xed, 0x37, 0x83, 0x38, 0x97, 0xcb, 0x3a, 0x47, 0x3b, 0xf3, 0x3c, 0x43,
    0x3d, 0xd4, 0x3e, 0x42, 0x3f, 0x89, 0x40, 0x41, 0xbb, 0xd9, 0xdf, 0xf1,
    0x9b, 0xd6, 0x44, 0x45, 0x8a, 0xc8, 0xe7, 0x46, 0x95, 0xa8, 0x48, 0x4a,
    0xe4, 0x49, 0xb1, 0xc1, 0x4b, 0x4f, 0xd0, 0x4c, 0x4d, 0xb6, 0xb5, 0x4e,
    0x99, 0x9a, 0xce, 0x50, 0x51, 0x81, 0x52, 0x9d, 0xbd, 0xda, 0x54, 0x61,
    0x55, 0x5f, 0x56, 0xf2, 0x57, 0x58, 0xcd, 0xe6, 0x59, 0x5e, 0x85, 0x5a,
    0x9f, 0x5b, 0x5c, 0xb9, 0x5d, 0x84, 0xfe, 0xab, 0xb3, 0xf7, 0xe1, 0x60,
    0xd3, 0xec, 0x62, 0x79, 0x63, 0xf4, 0xc3, 0x64, 0x65, 0x6f, 0x66, 0x67,
    0x94, 0x98, 0xd5, 0x68, 0x69, 0x6a, 0xbe, 0xd1, 0x6b, 0x6c, 0xac, 0xca,
    0x6d, 0x6e, 0xa2, 0xa3, 0xa4, 0xa5, 0xba, 0x70, 0xa9, 0x71, 0x72, 0x8d,
    0x73, 0x76, 0x74, 0x75, 0xa6, 0xaa, 0xb7, 0xbc, 0x77, 0x78, 0xbf, 0xc0,
    0xdc, 0xde, 0x7a, 0xef, 0xe3, 0x7b, 0xe8, 0x7c, 0xcf, 0x7d, 0x91, 0xf6,
  };
  // The sentinel reaches bit zero after eight bits have been consumed.
  uint8_t node = 0;
  do {
    if (input.bits == 1) input.bits = 0x100 | pgm_read_byte(input.ptr++);
    node = pgm_read_byte(edges + uint8_t(node * 2 + (input.bits & 1)));
    input.bits >>= 1;
  } while (!(node & 0x80));
  return node & 0x7f;
}

static inline Cursor locate(const PackedMessage* p) {
  return {reinterpret_cast<const uint8_t*>(p), 1};
}

#ifdef PC136_UI_PAGES
static Cursor __attribute__((noinline, noclone)) locate(uint16_t id) {
  Cursor input = {static_cast<const uint8_t*>(pgm_read_ptr(pages + (id >> 4))), 1};
  // Seek once per call, at most 15 messages. Never expand skipped phrases.
  for (uint8_t left = id & 15; left; --left)
    while (readSymbol(input) > lastSuffix) {}
  return input;
}

static inline Cursor locate(First t) { return locate(uint16_t(uint8_t(t))); }
static inline Cursor locate(Second t) { return locate(uint16_t(256u + uint8_t(t))); }
#endif

// Each output gets its own cursor. Stop at the first write failure.
static void __attribute__((noinline, noclone)) emitMessage(Print& dest, Cursor input) {
  for (;;) {
    uint8_t node = readSymbol(input);
    if (!node) return;
    if (node >= 32) {
      if (!dest.write(node)) return;
    } else {
      const char* text = dictionary + pgm_read_byte(offsets + node - 1);
      while (uint8_t c = pgm_read_byte(text++))
        if (!dest.write(c)) return;
      if (node <= lastSuffix) return;
    }
  }
}

}  // namespace PackedUi

void _print_Error();
void _print_FatalError() __attribute__((noreturn));
bool shouldWriteDisplayLog();

// Argument-dependent lookup selects these functions for PackedUi labels.
namespace PackedUi {
// Preserve output order, cursor movement and per-destination write errors.
// No decoded RAM string or re-use of the ROM transfer buffer.
static void __attribute__((noinline, noclone)) packedMessage(Cursor msg, bool line) {
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
  emitMessage(display, msg);
  if (line) display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  emitMessage(PcConsole, msg);
  if (line) PcConsole.println();
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) {
    emitMessage(myLog, msg);
    if (line) myLog.println();
  }
#endif
}

static void __attribute__((noinline, noclone)) print_Msg(const PackedMessage* t) {
  packedMessage(locate(t), false);
}
static void __attribute__((noinline, noclone)) println_Msg(const PackedMessage* t) {
  packedMessage(locate(t), true);
}
static void __attribute__((noinline, noclone)) printLineAndRefresh(const PackedMessage* t) {
  println_Msg(t);
  display_Update();
}
#ifdef PC136_UI_PAGES
static void __attribute__((noinline, noclone)) print_Msg(First t) {
  packedMessage(locate(t), false);
}
static void __attribute__((noinline, noclone)) println_Msg(First t) {
  packedMessage(locate(t), true);
}
static void __attribute__((noinline, noclone)) printLineAndRefresh(First t) {
  println_Msg(t);
  display_Update();
}
static void __attribute__((noinline, noclone)) print_Msg(Second t) {
  packedMessage(locate(t), false);
}
static void __attribute__((noinline, noclone)) println_Msg(Second t) {
  packedMessage(locate(t), true);
}
static void __attribute__((noinline, noclone)) printLineAndRefresh(Second t) {
  println_Msg(t);
  display_Update();
}
#endif
template<class T> static void __attribute__((noinline, noclone)) print_Error(T t) {
  println_Msg(t);
  _print_Error();
}
template<class T> static void __attribute__((noinline, noclone, noreturn)) print_FatalError(T t) {
  print_Error(t);
  _print_FatalError();
}
template<class T> static void __attribute__((noinline, noclone)) printAndRefresh(T t) {
  print_Msg(t);
  display_Update();
}
template<class T> static void __attribute__((noinline, noclone)) clearAndPrintFlashLine(T t) {
  display_Clear();
  println_Msg(t);
}
template<class T> static void __attribute__((noinline, noclone)) pcPrintFlash(T t) {
  emitMessage(PcConsole, locate(t));
}
template<class T> static void __attribute__((noinline, noclone)) pcPrintlnFlash(T t) {
  emitMessage(PcConsole, locate(t));
  PcConsole.println();
}
}  // namespace PackedUi

#else
#define UI_LABEL(name, text) static const char name[] PROGMEM = text
#define UI_SHARED_LABEL(name, key) static constexpr auto& name = SharedFlashText::key
#define UI_LABEL_PTR(ptr) FS(ptr)
#define UI_TEXT(text) F(text)
#define UI_SHARED(name) FS(SharedFlashText::name)
#endif
