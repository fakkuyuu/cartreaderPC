// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ReaderGraphics.h"

// Retain U8g2's ST7567 OS12864 controller, Arduino hardware SPI, GPIO and
// delay callbacks. Only the full-buffer graphics layer is shared with HW3.
class Hw5Lcd : public ReaderGraphics<true> {
  u8x8_t lcd;

public:
  Hw5Lcd() {
    u8x8_Setup(&lcd, u8x8_d_st7567_os12864, u8x8_cad_001,
               u8x8_byte_arduino_hw_spi, u8x8_gpio_and_delay_arduino);
    u8x8_SetPin_4Wire_HW_SPI(&lcd, 12, 11, 10);
  }
  void begin() {
    u8x8_InitDisplay(&lcd);
    clearDisplay();
    u8x8_SetPowerSave(&lcd, 0);
  }
  void setContrast(uint8_t value) { u8x8_SetContrast(&lcd, value); }
  void updateDisplay() {
    for (uint8_t row = 0; row < 8; ++row)
      u8x8_DrawTile(&lcd, 0, row, 16, pixels + uint16_t(row) * 128);
  }
  void sendBuffer() {
    updateDisplay();
    u8x8_RefreshDisplay(&lcd);
  }
  void clearDisplay() {
    memset(pixels, 0, sizeof(pixels));
    sendBuffer();
  }
};
