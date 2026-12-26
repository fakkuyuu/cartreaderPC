#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
using byte = uint8_t;
using __FlashStringHelper = char;
#define PROGMEM
#define F(text) text
#define FS(text) text
#define pgm_read_byte(p) (*(p))
constexpr char FSTRING_SPACE[] = " ";
std::string output, panel;
namespace PcLink {
  bool active;
  bool connected() { return active; }
}
void println_Msg(const char* text) { panel += text; panel += '\n'; }
struct {
  void print(const char* s) { output += s; }
  void print(uint32_t n) { output += std::to_string(n); }
  template<class T> void println(T value) { print(value); output += "\r\n"; }
} PcConsole;
#include "actual.h"

int main() {
  for (unsigned i = 0; i < 256; ++i) {
    for (bool connected : {false, true, true}) {
      PcLink::active = connected;
      output.clear();
      old::led(i);
      const auto expected = output;
      output.clear();
      current::led(i);
      assert(output == expected);
    }
  }
  for (const char* mode : {"", "menu", "nes-reset-supported"}) {
    output.clear();
    old::reportControlMode(mode);
    const auto expected = output;
    output.clear();
    current::reportControlMode(mode);
    assert(output == expected);
  }
  for (uint32_t n : {0U, 1U, 19U, 20U, 21U, 255U, 65535U, 16777215U, 2147483647U, 4294967295U}) {
    uint32_t data[] = {11, n, 42};
    current::countVerifyMismatch(data[1]);
    assert(data[0] == 11 && data[1] == n + 1 && data[2] == 42);
    output.clear();
    old::pcPrintSdMetric("a=", n);
    old::pcPrintSdMetricLine("\tb=", n);
    const auto expected = output;
    output.clear();
    current::pcPrintSdMetric("a=", n);
    current::pcPrintSdMetricLine("\tb=", n);
    assert(output == expected);
  }
  output.clear();
  current::printSpaceLine();
  assert(output.empty() && panel == " \n");
  puts("PASS 768 LED events, control mode, SD decimal fields, space line and 32-bit carry");
}
