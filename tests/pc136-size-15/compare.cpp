// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
#include "u8g2.h"
#include "ConnectedReaderDisplay.h"

struct Print {
  virtual size_t write(uint8_t) = 0;
};

struct Bus {
  std::vector<unsigned long> log;
  void begin() { log.push_back(256); }
  void setClock(unsigned long c) { log.push_back(c); }
  void beginTransmission(uint8_t address) { log.push_back(512 + address); }
  void write(uint8_t b) { log.push_back(b); }
  void write(const uint8_t* p, size_t n) { while (n--) write(*p++); }
  void endTransmission() { log.push_back(257); }
} Wire, reference;
void delay(unsigned long ms) { Wire.log.push_back(1024 + ms); }
namespace PcLink {
  bool active;
  bool connected() { return active; }
}
#ifdef PC136_PACKED_FONT
#include "ReaderFont.h"
#endif
#ifdef TEST_LCD
#include "../pc136-size-40/lcd.h"
static ConnectedReaderDisplay<Hw5Lcd,true> screen;
#else
#include "Hw3Oled.h"
static ConnectedReaderDisplay<Hw3Oled,false> screen;
#endif
static u8g2_t old;
static uint8_t image[1024];
static const uint8_t font[] = {
#include "font.inc"
};

static uint8_t gpio(u8x8_t*, uint8_t msg, uint8_t n, void*) {
  if (msg == U8X8_MSG_DELAY_MILLI) reference.log.push_back(1024 + n);
  return 1;
}
static uint8_t bus(u8x8_t* d, uint8_t msg, uint8_t n, void* data) {
  switch (msg) {
    case U8X8_MSG_BYTE_INIT: reference.begin(); break;
    case U8X8_MSG_BYTE_START_TRANSFER:
      reference.setClock(100000UL * d->display_info->i2c_bus_clock_100kHz);
      reference.beginTransmission(u8x8_GetI2CAddress(d) >> 1);
      break;
    case U8X8_MSG_BYTE_SEND: reference.write(static_cast<uint8_t*>(data), n); break;
    case U8X8_MSG_BYTE_END_TRANSFER: reference.endTransmission(); break;
  }
  return 1;
}
static unsigned transfers;
static void verify() {
  assert(!reference.log.empty() && reference.log == Wire.log);
  assert(!memcmp(screen.getBufferPtr(), image, sizeof(image)));
  reference.log.clear();
  Wire.log.clear();
  ++transfers;
}
#ifdef ENABLE_CONTROLLERTEST
static void checkControllerGraphics(uint8_t color) {
  // Re-seed for every stroke so overlapping lines cannot mask mismatches.
  auto setup = [=]() {
    memset(image, color ? 0 : 0xff, sizeof(image));
    memcpy(screen.getBufferPtr(), image, sizeof(image));
  };
  auto same = []() { assert(!memcmp(screen.getBufferPtr(), image, sizeof(image))); };
  setup();
  screen.setCursor(7, 11);
  screen.drawStr(32, 8, "Controller Test");
  u8g2_DrawStr(&old, 32, 8, "Controller Test");
  screen.drawStr(100, 55, "-128");
  u8g2_DrawStr(&old, 100, 55, "-128");
  assert(screen.tx == 7 && screen.ty == 11);
  same();
  setup();
  screen.drawFrame(22, 15, 81, 21);
  u8g2_DrawFrame(&old, 22, 15, 81, 21);
  same();
  for (int x = 2; x <= 65; ++x) {
    for (int y = 5; y <= 68; ++y) {
      setup();
      screen.drawCircle(x, y, 2);
      u8g2_DrawCircle(&old, x, y, 2, U8G2_DRAW_ALL);
      same();
    }
  }
  auto line = [&](uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
    setup();
    screen.drawLine(a, b, c, d);
    u8g2_DrawLine(&old, a, b, c, d);
    same();
  };
  for (int i=1; i<=127; ++i) line(22+i,15,22+i,35);
  for (int x=-8; x<=55; ++x) {
    for (int y=-7; y<=56; ++y) {
      line(24,24,x,y);
      line(x,y,24,24);
      line(x,y,47-x,49-y);
      line(47-x,49-y,x,y);
    }
  }
  setup();
  printf("PASS controller primitives, color %u\n", color);
}
#endif

int main() {
#ifdef TEST_LCD
  u8g2_SetupDisplay(&old, u8x8_d_st7567_os12864, u8x8_cad_001, referenceBus, referenceBus);
  u8g2_SetupBuffer(&old, image, 8, u8g2_ll_hvline_vertical_top_lsb, U8G2_R2);
#else
  u8g2_SetupDisplay(&old, u8x8_d_ssd1306_128x64_noname, u8x8_cad_ssd13xx_fast_i2c, bus, gpio);
  u8g2_SetupBuffer(&old, image, 8, u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);
#endif
  u8g2_InitDisplay(&old);
  u8g2_ClearDisplay(&old);
  u8g2_SetPowerSave(&old, 0);
  screen.begin();
  verify();
  u8g2_SetFont(&old, font);
#ifdef TEST_LCD
  u8g2_SetContrast(&old, 40);
  screen.setContrast(40);
  verify();
#endif
#ifdef PC136_PACKED_FONT
  screen.setFont(readerFont);
#else
  screen.setFont(font);
#endif
  unsigned checks = 0;
  for (uint8_t color : {0, 1}) {
    screen.setDrawColor(color);
    u8g2_SetDrawColor(&old, color);
#ifdef ENABLE_CONTROLLERTEST
    checkControllerGraphics(color);
#endif
    for (unsigned x : {0,1,77,119,124,127,128,255,256,65534}) {
      for (unsigned y = 0; y < 76; ++y) {
        for (unsigned c = 0; c < 256; ++c) {
          memset(image, c ^ 0x55, sizeof(image));
          memcpy(screen.getBufferPtr(), image, sizeof(image));
          screen.setCursor(x,y);
          assert(screen.write(c) == 1);
          uint16_t code = u8x8_ascii_next(u8g2_GetU8x8(&old), c);
          u8g2_uint_t end = x;
          if (code < 0xfffe) end += u8g2_DrawGlyph(&old, x, y, code);
          if (end != screen.tx || screen.ty != y || memcmp(screen.getBufferPtr(), image, sizeof(image))) {
            fprintf(stderr, "glyph %u x=%u y=%u color=%u cursor=%u expected=%u\n",
                    c,x,y,color,unsigned(screen.tx),unsigned(end));
            return 2;
          }
          ++checks;
        }
      }
    }
    for (unsigned y = 0; y < 64; ++y) {
      screen.drawLine(0,y,128,y);
      u8g2_DrawLine(&old,0,y,128,y);
      assert(!memcmp(screen.getBufferPtr(), image, sizeof(image)));
    }
    screen.drawBox(1,11,3,3);
    u8g2_DrawBox(&old,1,11,3,3);
    screen.drawBox(0,0,128,9);
    u8g2_DrawBox(&old,0,0,128,9);
    assert(!memcmp(screen.getBufferPtr(), image, sizeof(image)));
    for (int i = 0; i < 1024; ++i) image[i] = i * 31 + color;
    memcpy(screen.getBufferPtr(), image, sizeof(image));
    for (bool connected : {false, true, false}) {
      PcLink::active = connected;
      uint8_t saved[9];
#ifdef TEST_LCD
      uint8_t* corner = image;
#else
      uint8_t* corner = image + 1015;
#endif
      memcpy(saved, corner, 9);
      if (connected) {
#ifdef TEST_LCD
        const uint8_t badge[] = {0x11,0x11,0x0e,0,0x08,0x14,0x1f,0,0};
        for (int i = 0; i < 9; ++i) corner[i] = (saved[i]&128) | badge[i];
#else
        const uint8_t badge[] = {0,0,0xf8,0x28,0x10,0,0x70,0x88,0x88};
        for (int i = 0; i < 9; ++i) corner[i] = (saved[i]&1) | badge[i];
#endif
      }
      u8g2_UpdateDisplay(&old);
      memcpy(corner, saved, 9);
      screen.updateDisplay();
      verify();
      assert(screen.getDrawColor() == color);
    }
    u8g2_ClearDisplay(&old);
    screen.clearDisplay();
    verify();
  }
  printf("PASS: %u glyph/cursor cases, 128 horizontal lines, boxes, %u display traces including PC badge and disconnect.\n", checks, transfers);
}
