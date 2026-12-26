// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdint>
#include <cstring>
#include <string>
#define PROGMEM
#define F(x) (x)
#define FS(x) (x)
#include "SharedFlashText.h"

static std::string events;
struct Print {
  char id;
  int left;
  explicit Print(char name) : id(name), left(-1) {}
  size_t write(uint8_t c) {
    if (!left) {
      events += '!';
      return 0;
    }
    if (left > 0) --left;
    events += id;
    events += char(c);
    return 1;
  }
  void advanceDisplayRow() { events += '>'; }
  void println() { events += id; events += '\n'; }
};
Print display('d'), PcConsole('p'), myLog('l');
static bool logging = true;
bool shouldWriteDisplayLog() { events += '?'; return logging; }
void display_Clear() { events += 'C'; }
void display_Update() { events += 'U'; }
void _print_Error() { events += 'E'; }
[[noreturn]] void _print_FatalError() { events += 'F'; throw 1; }

// Exercise the production condition after loading the host system headers.
#undef __GNUC__
#undef __GNUC_MINOR__
#define __GNUC__ 15
#define __GNUC_MINOR__ 2
#define __AVR_ATmega2560__
#define HW3
#define PC_MENU
#define PC_DUAL_STORAGE
#define SPI_DRIVER_SELECT 3
#define ENABLE_GBX
#define ENABLE_MD
#define ENABLE_N64
#ifndef SMALL
#define ENABLE_SNES
#endif
#define ENABLE_OLED
#define ENABLE_SERIAL
#define ENABLE_GLOBAL_LOG
#include "PackedMessages.h"

#if defined(SMALL) || defined(PC136_DISABLE_AUTO_OPTIMIZE)
static void check(const char* message, const char* expected) {
  assert(!strcmp(message, expected));
}
#else
static_assert(!PackedUi::eligible("Press Button..."), "logged prompt");
static_assert(!PackedUi::eligible("Press Button..xx"), "14-byte match");
static_assert(!PackedUi::eligible("Select file"), "logged prompt");
static_assert(PackedUi::eligible("Select fi"), "short prefix");

static void expect(const std::string& expected) {
  assert(events == expected);
  events.clear();
}

static void check(const PackedUi::PackedMessage* message, const char* expected) {
  std::string text;
  for (const char* p = expected; *p; ++p) {
    text += 'd';
    text += *p;
  }
  emitMessage(display, message);
  expect(text);
}

static void checkOutputs() {
  const auto msg = UI_TEXT("ab");
  const std::string plain = "dadbpapb?lalb";
  const std::string line = "dadb>papbp\n?lalbl\n";
  print_Msg(msg); expect(plain);
  println_Msg(msg); expect(line);
  print_Error(msg); expect(line+"E");
  try { print_FatalError(msg); } catch (int e) { assert(e == 1); }
  expect(line+"EF");
  printAndRefresh(msg); expect(plain+"U");
  printLineAndRefresh(msg); expect(line+"U");
  clearAndPrintFlashLine(msg); expect("C"+line);
  pcPrintFlash(msg); expect("papb");
  pcPrintlnFlash(msg); expect("papbp\n");
  logging = false;
  println_Msg(msg); expect("dadb>papbp\n?");
  print_Msg(msg); expect("dadbpapb?");
  logging = true;
  display.left = 1;
  PcConsole.left = 0;
  myLog.left = 1;
  println_Msg(msg); expect("da!>!p\n?la!l\n");
}
#endif

int main() {
  #include "messages.inc"
#if !defined(SMALL) && !defined(PC136_DISABLE_AUTO_OPTIMIZE)
  checkOutputs();
#endif
}
