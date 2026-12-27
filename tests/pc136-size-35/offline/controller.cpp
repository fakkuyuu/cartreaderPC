// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <avr/pgmspace.h>
#include "CompactText.h"

using byte = uint8_t;
using boolean = bool;
#define ENABLE_SERIAL
#define ENABLE_OLED
#define PROGMEM
#define DEC 10
#define F(x) x
#define FS(x) x
#define strcpy_P strcpy
#define strlen_P strlen
#define memcpy_P memcpy
static void itoa(int n, char* s, int base) { assert(base == 10); sprintf(s, "%d", n); }
struct String : std::string {
  using std::string::string;
  String() = default;
  String(const std::string& s): std::string(s) {}
  explicit String(int n, int base=10): std::string(std::to_string(n)) { assert(base == 10); }
  void toCharArray(char* dest, size_t n) const { assert(n > size()); strcpy(dest, c_str()); }
};

static std::string trace;
struct Screen {
  void drawStr(byte x, byte y, const char* s) { trace += 'T'; trace += x; trace += y; trace += s; trace += '|'; }
  void drawPixel(byte x, byte y) { trace += 'P'; trace += x; trace += y; }
  void drawLine(byte a, byte b, byte c, byte d) { trace += 'L'; trace += a; trace += b; trace += c; trace += d; }
  void drawFrame(byte a, byte b, byte c, byte d) { trace += 'F'; drawLine(a,b,c,d); }
  void drawCircle(byte a, byte b, byte r) { trace += 'O'; trace += a; trace += b; trace += r; }
  void updateDisplay() { trace += 'U'; }
  void clearDisplay() { trace += 'C'; }
  void setDrawColor(byte value) { trace += 'I'; trace += value; }
} display;
void display_Clear_Slow() { trace += 'S'; }
struct Console {
  void print(const String& s) { trace += s; }
  void println(const String& s) { trace += s; trace += '\n'; }
} PcConsole;

struct Frame { byte data[4]; };
static std::vector<Frame> frames;
static size_t pos;
static void sample(unsigned key, int x=0, int y=0) {
  frames.push_back({{byte(key >> 8), byte(key), byte(x), byte(y)}});
}
static void release(unsigned key, int x=0, int y=0) { sample(key); sample(0,x,y); }
void noInterrupts() {}
void interrupts() {}
void sendJoyBus(const byte* p, size_t n) { assert(n==1 && *p==1); }
void recvJoyBus(byte* data, size_t n) {
  assert(n==4 && pos < frames.size());
  memcpy(data, frames[pos++].data, n);
}
namespace before {
#include "old.h"
}
namespace after {
#include "current.h"
}

static void compare(void (*a)(), void (*b)()) {
  before::quit = after::quit = true;
  pos=0; trace.clear(); a(); assert(pos == frames.size());
  const auto expected = trace;
  pos=0; trace.clear(); b(); assert(pos == frames.size());
  assert(trace == expected);
  frames.clear();
}
int main() {
  for (unsigned n=0; n<65536; ++n) {
    sample(n, n, n>>8);
    pos=0; before::get_button();
    pos=0; after::get_button();
    assert(before::button == after::n64ButtonLabel());
    frames.clear();
  }
  constexpr unsigned start=0x1000, z=0x2000, a=0x8000;
  for (int loop=0; loop<2; ++loop) {
    if (loop) release(start); // Return to the button screen after quitting on page four.
    sample(0); sample(0);
    for (int i=0; i<16; ++i) release(1u<<i, -128, 127);
    // The START release in the loop advanced to the range screen.
    for (int i=-128; i<128; ++i) sample(0,i,-1-i);
    release(z);
    for (int i=-128; i<128; ++i) sample(0,i,-1-i);
    release(start);
    for (int i=-128; i<128; ++i) sample(0,i,-1-i);
    release(z); release(start);
    for (int i=0; i<8; ++i) {
      sample(a); sample(a); sample(0,i*33-128,127-i*32);
    }
    sample(0); release(a); sample(0); release(a); sample(0);
    release(z);
    compare(before::controllerTest_Display, after::controllerTest_Display);
    assert(before::startscreen == after::startscreen && after::startscreen == 4);
    assert(before::test == after::stickTestStep && !after::stickTestStep);
  }
  for (int i=-128;i<128;++i) sample(a,i,-1-i);
  release(z);
  compare(before::controllerTest_Serial, after::controllerTest_Serial);
  puts("PASS 65536 button masks, controller UI, benchmark, re-entry and serial output");
}
