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
// arrays at compile time. At runtime only the tree and the selected messages
// are needed. The alphabet is the terminator followed by printable ASCII.
// The host tests check every symbol, bit boundary and converted message.
namespace PackedUi {
struct PackedMessage;
struct Code { uint16_t bits; uint8_t width; };
// Static Huffman codes in transmission order, least significant bit first.
// This table is used only by constant expressions.
constexpr Code codes[] = {
  {0x0009, 4}, {0x0002, 3}, {0x001d, 9}, {0x0b2e,13}, {0x1b2e,13}, {0x072e,13},
  {0x0734,11}, {0x172e,13}, {0x0c5d,12}, {0x01f1, 9}, {0x00dd, 9}, {0x012e,11},
  {0x0137,12}, {0x0937,12}, {0x0034, 9}, {0x003d, 6}, {0x00b4, 8}, {0x00ad, 8},
  {0x00b7, 8}, {0x0074, 7}, {0x002d, 9}, {0x011d, 9}, {0x002e, 9}, {0x0037, 9},
  {0x0f2e,13}, {0x015d, 9}, {0x00ae, 9}, {0x006d, 7}, {0x0537,12}, {0x1f2e,13},
  {0x025d,10}, {0x052e,11}, {0x032e,12}, {0x01ae,13}, {0x003c, 6}, {0x0067, 7},
  {0x002b, 6}, {0x0077, 7}, {0x0011, 6}, {0x0027, 7}, {0x006e, 7}, {0x0017, 8},
  {0x0056, 7}, {0x11ae,13}, {0x009d, 8}, {0x00d7, 8}, {0x000e, 6}, {0x007e, 7},
  {0x0031, 7}, {0x000d, 7}, {0x005d,11}, {0x000b, 6}, {0x0004, 5}, {0x004d, 7},
  {0x0071, 8}, {0x00f1, 9}, {0x0097, 8}, {0x0337,10}, {0x0134,10}, {0x03ae,10},
  {0x0008, 7}, {0x09ae,13}, {0x0048, 7}, {0x19ae,13}, {0x0d37,12}, {0x05ae,13},
  {0x000f, 5}, {0x0057, 8}, {0x0007, 6}, {0x0018, 5}, {0x0005, 4}, {0x0036, 6},
  {0x001e, 6}, {0x000c, 6}, {0x001f, 5}, {0x15ae,13}, {0x003e, 7}, {0x0006, 5},
  {0x0014, 6}, {0x0003, 5}, {0x0013, 5}, {0x0028, 6}, {0x0334,11}, {0x0000, 4},
  {0x0001, 5}, {0x001b, 5}, {0x001c, 6}, {0x002c, 7}, {0x006c, 7}, {0x012d, 9},
  {0x0016, 7}, {0x01dd, 9}, {0x0dae,13}, {0x1dae,13}, {0x045d,13}, {0x145d,13},
};
constexpr Code code(char c) {
  return codes[c ? uint8_t(c) - 31u : 0];
}
constexpr unsigned bitCount(const char* p) {
  return code(*p).width + (*p ? bitCount(p+1) : 0);
}
// Skip whole codes up to the requested byte, then take the low bits
// from as many following codes as needed. Pad after the end symbol.
constexpr uint8_t octet(const char* p, unsigned skip, uint8_t need = 8) {
  return skip >= code(*p).width
      ? octet(p+1, skip-code(*p).width, need)
      : (code(*p).bits >> skip) |
          ((*p && code(*p).width-skip < need)
           ? octet(p+1, 0, need-(code(*p).width-skip)) << (code(*p).width-skip) : 0);
}

// The Flash-string println overload suppresses two log prefixes. Keep
// those strings on the original path, including longer matching prompts.
constexpr bool startsWith(const char* text, const char* prefix) {
  return !*prefix || (*text == *prefix && startsWith(text+1, prefix+1));
}
constexpr bool eligible(const char* p) {
  return !startsWith(p, "Press Button..") && !startsWith(p, "Select fil");
}

template<unsigned... I> struct Indices {};
template<unsigned N> using Range = Indices<__integer_pack(N)...>;
template<unsigned N> struct Bytes { uint8_t data[N]; };
template<unsigned... I>
constexpr Bytes<sizeof...(I)> pack(const char* p, Indices<I...>) {
  return {{octet(p, 8*I)...}};
}
}  // namespace PackedUi

#define UI_TEXT(text) (__extension__({ \
  static_assert(PackedUi::eligible(text), "Use the original Flash-string log filter"); \
  static constexpr auto encoded PROGMEM = PackedUi::pack(text, PackedUi::Range<(PackedUi::bitCount(text)+7)/8>()); \
  reinterpret_cast<const PackedUi::PackedMessage*>(&encoded); }))

// One array per named phrase even if it is used in more than one tab.
namespace PackedUi {
template<const char* Text> static inline __attribute__((always_inline)) const PackedMessage* shared() {
  return UI_TEXT(Text);
}
#define UI_SHARED(name) PackedUi::shared<SharedFlashText::name>()

static void __attribute__((noinline, noclone)) emitMessage(Print& dest, const PackedMessage* message) {
  // Internal edges are node indices. Leaves store bit 7 and the output byte.
  // Stop writing on the first zero result, like Print::print(FlashString).
  static const uint8_t edges[] PROGMEM = {
    0x01, 0x30, 0x02, 0x13, 0x03, 0x07, 0xf2, 0x04, 0x05, 0xe4, 0x06, 0xf0,
    0xdb, 0xdd, 0x08, 0x0f, 0xd3, 0x09, 0xed, 0x0a, 0x0b, 0xb2, 0x0c, 0xaf,
    0xad, 0x0d, 0xd9, 0x0e, 0xf1, 0xa5, 0x10, 0x12, 0xe8, 0x11, 0xf6, 0xf7,
    0xf5, 0xc1, 0xa0, 0x14, 0x15, 0x18, 0xec, 0x16, 0x17, 0xe6, 0xf9, 0xc9,
    0x19, 0x2e, 0xcd, 0x1a, 0x1b, 0xc7, 0x1c, 0x25, 0xb5, 0x1d, 0x1e, 0x1f,
    0xaa, 0xbe, 0x20, 0x22, 0xbf, 0x21, 0xa2, 0xa3, 0x23, 0x24, 0xa4, 0xa6,
    0xb7, 0xbc, 0xb9, 0x26, 0x27, 0xda, 0x28, 0x2b, 0x29, 0x2a, 0xc0, 0xca,
    0xdc, 0xde, 0x2c, 0x2d, 0xe0, 0xea, 0xfb, 0xfc, 0xe7, 0x2f, 0xeb, 0xce,
    0x31, 0x4a, 0x32, 0x38, 0x33, 0x80, 0xf3, 0x34, 0xc5, 0x35, 0xcf, 0x36,
    0xd5, 0x37, 0xd6, 0xa8, 0xe5, 0x39, 0x3a, 0x3f, 0x3b, 0x3c, 0xd0, 0xd4,
    0x3d, 0xba, 0x3e, 0xb0, 0xb3, 0xf8, 0x40, 0xae, 0x41, 0x43, 0x42, 0xcb,
    0xa1, 0xb4, 0x44, 0x49, 0x45, 0xb8, 0x46, 0xbd, 0xd1, 0x47, 0x48, 0xa7,
    0xfd, 0xfe, 0xa9, 0xfa, 0x4b, 0x4f, 0x4c, 0x4d, 0xee, 0xef, 0x4e, 0xf4,
    0xd2, 0xc3, 0x50, 0x5e, 0x51, 0x53, 0xe3, 0x52, 0xc6, 0xc2, 0x54, 0x57,
    0x55, 0x56, 0xc8, 0xd7, 0xe2, 0xcc, 0x58, 0xc4, 0x59, 0xb1, 0xb6, 0x5a,
    0x5b, 0xd8, 0x5c, 0x5d, 0xab, 0xac, 0xbb, 0xdf, 0xe1, 0xe9,
  };
  const uint8_t* ptr = reinterpret_cast<const uint8_t*>(message);
  // A sentinel above each byte reaches bit zero when all eight bits are used.
  uint16_t bits = 1;
  uint8_t node = 0;
  for (;;) {
    if (bits == 1) bits = 0x100 | pgm_read_byte(ptr++);
    node = pgm_read_byte(edges + (uint8_t)(node * 2 + (bits & 1)));
    bits >>= 1;
    if (node & 0x80) {
      node &= 0x7f;
      if (!node || !dest.write(node)) break;
      node = 0;
    }
  }
}

}  // namespace PackedUi

void _print_Error();
void _print_FatalError() __attribute__((noreturn));
bool shouldWriteDisplayLog();

// Argument-dependent lookup selects these overloads only for PackedMessage.
namespace PackedUi {
// Preserve output order, cursor movement and per-destination write errors.
// No decoded RAM string or re-use of the ROM transfer buffer.
static void __attribute__((noinline, noclone)) packedMessage(const PackedMessage* msg, bool line) {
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
  packedMessage(t, false);
}
static void __attribute__((noinline, noclone)) println_Msg(const PackedMessage* t) {
  packedMessage(t, true);
}
static void __attribute__((noinline, noclone)) print_Error(const PackedMessage* t) {
  println_Msg(t);
  _print_Error();
}
static void __attribute__((noinline, noclone, noreturn)) print_FatalError(const PackedMessage* t) {
  print_Error(t);
  _print_FatalError();
}
static void __attribute__((noinline, noclone)) printLineAndRefresh(const PackedMessage* t) {
  println_Msg(t);
  display_Update();
}
static void __attribute__((noinline, noclone)) printAndRefresh(const PackedMessage* t) {
  print_Msg(t);
  display_Update();
}
static void __attribute__((noinline, noclone)) clearAndPrintFlashLine(const PackedMessage* t) {
  display_Clear();
  println_Msg(t);
}
static void __attribute__((noinline, noclone)) pcPrintFlash(const PackedMessage* t) {
  emitMessage(PcConsole, t);
}
static void __attribute__((noinline, noclone)) pcPrintlnFlash(const PackedMessage* t) {
  emitMessage(PcConsole, t);
  PcConsole.println();
}
}  // namespace PackedUi

#else
#define UI_TEXT(text) F(text)
#define UI_SHARED(name) FS(SharedFlashText::name)
#endif
