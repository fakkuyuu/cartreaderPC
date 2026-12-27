// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ReaderBus.h"
#include "ReaderGraphics.h"

// HW3 only: SSD1306 NONAME 128x64, R0, full buffer, no reset pin.
class Hw3Oled : public ReaderGraphics<false> {
  static void startPacket(uint8_t control) {
#ifndef U8X8_DO_NOT_SET_WIRE_CLOCK
    readerBus.setClock(400000UL);
#endif
    readerBus.beginTransmission(uint8_t(0x3c));
    readerBus.write(control);
  }

  static void command(uint8_t op) {
    startPacket(0);
    readerBus.write(op);
    readerBus.endTransmission();
  }

public:
  void begin() {
    readerBus.begin();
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
      readerBus.write(pgm_read_byte(init + i));
      uint8_t arg = pgm_read_byte(init + i + 1);
      if (arg != 0xff) readerBus.write(arg);
      readerBus.endTransmission();
    }
    clearDisplay();
    command(0xaf);
  }

  void updateDisplay() {
    const uint8_t* p = pixels;
    for (uint8_t page = 0; page < 8; ++page) {
      command(0x40);
      startPacket(0);
      readerBus.write(uint8_t(0x10));
      readerBus.write(uint8_t(0));
      readerBus.write(uint8_t(0xb0 + page));
      readerBus.endTransmission();
      for (uint8_t left = 128; left; ) {
        const uint8_t n = left > 24 ? 24 : left;
        startPacket(0x40);
        readerBus.write(p, n);
        readerBus.endTransmission();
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
};
