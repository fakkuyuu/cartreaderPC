// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Wire.h>
#include <avr/pgmspace.h>
#include <string.h>

// HW3 only: SSD1306 NONAME 128x64, R0, full buffer, no reset pin.
// The controller tester still uses U8g2's general graphics primitives.
class Hw3Oled : public Print {
  uint8_t pixels[1024];
  uint8_t ink = 1;
  const uint8_t* font = nullptr;

  static void startPacket(uint8_t control) {
#ifndef U8X8_DO_NOT_SET_WIRE_CLOCK
    Wire.setClock(400000UL);
#endif
    Wire.beginTransmission(uint8_t(0x3c));
    Wire.write(control);
  }

  static void command(uint8_t op) {
    startPacket(0);
    Wire.write(op);
    Wire.endTransmission();
  }

  void pixel(u8g2_uint_t x, u8g2_uint_t y, uint8_t color) {
    if (x >= 128 || y >= 64) return;
    uint8_t& column = pixels[uint16_t(y >> 3) * 128 + x];
    const uint8_t mask = 1U << (y & 7);
    if (color) column |= mask;
    else column &= ~mask;
  }

  // U8g2 glyphs store fields least significant bit first. Each run pair
  // may repeat across scan lines before the next pair is decoded.
  struct Glyph {
    const uint8_t* data;
    uint8_t shift;
    uint8_t take(uint8_t bits) {
      uint8_t value = pgm_read_word(data) >> shift;
      shift += bits;
      data += shift >> 3;
      shift &= 7;
      return value & ((1U << bits) - 1);
    }
    int8_t offset(uint8_t bits) {
      return int8_t(take(bits)) - (1 << (bits - 1));
    }
  };

public:
  u8g2_uint_t tx = 0, ty = 0;

  void begin() {
    Wire.begin();
    delay(100);
    delay(100);
    delay(100);
    // Same command boundaries as U8g2's SSD1306 fast I2C driver.
    // Pairs of command and optional argument (0xff denotes no argument).
    static const uint8_t init[] PROGMEM = {
      0xae,0xff, 0xd5,0x80, 0xa8,0x3f, 0xd3,0x00,
      0x40,0xff, 0x8d,0x14, 0x20,0x00, 0xa1,0xff,
      0xc8,0xff, 0xda,0x12, 0x81,0xcf, 0xd9,0xf1,
      0xdb,0x40, 0x2e,0xff, 0xa4,0xff, 0xa6,0xff
    };
    for (uint8_t i = 0; i < sizeof(init); i += 2) {
      startPacket(0);
      Wire.write(pgm_read_byte(init + i));
      uint8_t arg = pgm_read_byte(init + i + 1);
      if (arg != 0xff) Wire.write(arg);
      Wire.endTransmission();
    }
    clearDisplay();
    command(0xaf);
  }

  uint8_t* getBufferPtr() { return pixels; }
  uint8_t getBufferTileWidth() const { return 16; }
  uint8_t getBufferTileHeight() const { return 8; }
  uint8_t getDrawColor() const { return ink; }
  void setDrawColor(uint8_t color) { ink = color; }
  void setFont(const uint8_t* f) { font = f; }
  void setCursor(u8g2_uint_t x, u8g2_uint_t y) { tx = x; ty = y; }

  void updateDisplay() {
    const uint8_t* p = pixels;
    for (uint8_t page = 0; page < 8; ++page) {
      command(0x40);
      startPacket(0);
      Wire.write(uint8_t(0x10));
      Wire.write(uint8_t(0));
      Wire.write(uint8_t(0xb0 + page));
      Wire.endTransmission();
      for (uint8_t left = 128; left; ) {
        const uint8_t n = left > 24 ? 24 : left;
        startPacket(0x40);
        Wire.write(p, n);
        Wire.endTransmission();
        p += n;
        left -= n;
      }
    }
  }
  void sendBuffer() { updateDisplay(); }
  void clearDisplay() {
    memset(pixels, 0, sizeof(pixels));
    updateDisplay();
  }

  void drawPixel(uint8_t x, uint8_t y) { pixel(x, y, ink); }
  void drawBox(uint8_t x, uint8_t y, uint8_t w, uint8_t h) {
    for (uint8_t row = 0; row < h; ++row)
      for (uint8_t i = 0; i < w; ++i) pixel(x + i, y + row, ink);
  }
  // All non-controller UI lines are left-to-right and horizontal.
  void drawLine(uint8_t x, uint8_t y, uint8_t endX, uint8_t) {
    drawBox(x, y, endX - x + 1, 1);
  }

  using Print::write;
  size_t write(uint8_t c) override {
    if (!font || c < 32 || c > 126) return 1;
    const uint8_t* p = font + 23;
    if (c >= 'A') {
      const uint8_t* index = font + (c >= 'a' ? 19 : 17);
      p += (uint16_t(pgm_read_byte(index)) << 8) | pgm_read_byte(index + 1);
    }
    while (pgm_read_byte(p) != c) {
      uint8_t size = pgm_read_byte(p + 1);
      if (!size) return 1;
      p += size;
    }
    Glyph glyph = {p + 2, 0};
    uint8_t w = glyph.take(pgm_read_byte(font + 4));
    uint8_t h = glyph.take(pgm_read_byte(font + 5));
    u8g2_uint_t x = tx + glyph.offset(pgm_read_byte(font + 6));
    u8g2_uint_t y = ty - h - glyph.offset(pgm_read_byte(font + 7));
    tx += glyph.offset(pgm_read_byte(font + 8));
    if (!w || !h) return 1;
    const uint8_t zeroBits = pgm_read_byte(font + 2);
    const uint8_t oneBits = pgm_read_byte(font + 3);
    uint8_t col = 0;
    while (h) {
      uint8_t zeros = glyph.take(zeroBits);
      uint8_t count = zeros + glyph.take(oneBits);
      do {
        for (uint8_t i = 0; i < count; ++i) {
          pixel(x + col, y, ink ^ (i < zeros));
          if (++col == w) {
            col = 0;
            ++y;
            if (!--h) return 1;
          }
        }
      } while (glyph.take(1));
    }
    return 1;
  }
};
