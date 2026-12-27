// SPDX-License-Identifier: GPL-3.0-or-later
// Observe every hardware SPI and GPIO callback, including the actual tile
// contents. Both drivers use the portable U8g2 ST7567 implementation.
static uint8_t trace(Bus& target, uint8_t msg, uint8_t n, void* data) {
  target.log.push_back(0x10000UL + 256UL * msg + n);
  if (msg == U8X8_MSG_BYTE_SEND) target.write(static_cast<uint8_t*>(data), n);
  return 1;
}
static uint8_t referenceBus(u8x8_t*, uint8_t msg, uint8_t n, void* data) {
  return trace(reference, msg, n, data);
}
static uint8_t u8x8_byte_arduino_hw_spi(u8x8_t*, uint8_t msg, uint8_t n, void* data) {
  return trace(Wire, msg, n, data);
}
static uint8_t u8x8_gpio_and_delay_arduino(u8x8_t*, uint8_t msg, uint8_t n, void* data) {
  return trace(Wire, msg, n, data);
}
static void u8x8_SetPin_4Wire_HW_SPI(u8x8_t*, uint8_t cs, uint8_t dc, uint8_t reset) {
  assert(cs == 12 && dc == 11 && reset == 10);
}
#include "Hw5Lcd.h"
