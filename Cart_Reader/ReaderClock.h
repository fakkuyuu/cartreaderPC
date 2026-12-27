// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ReaderBus.h"
#ifndef PC136_LOCAL_PRESETS
#include <si5351.h>
#endif

// HW3 and the portable HW5 build use the same fixed presets. Keep Etherkit
// for calibration, other crystal frequencies and other hardware.
#if (defined(HW3) || (defined(HW5) && defined(PC136_READER_BUS))) && \
    !defined(OPTION_CLOCKGEN_CALIBRATION) && !defined(OPTION_CLOCKGEN_USE_CALIBRATION) && \
    defined(__OPTIMIZE__) && SI5351_XTAL_FREQ == 25000000 && SI5351_PLL_FIXED == 80000000000ULL && \
    SI5351_FREQ_MULT == 100 && RFRAC_DENOM == 1000000 && SI5351_CLKOUT_MIN_FREQ == 4000
#include <avr/pgmspace.h>

// Fixed-frequency subset of Etherkit Si5351Arduino v2.2.0 (Jason Milldrum
// and Dana H. Myers, GPL-3.0-or-later). Keep the transaction order, including
// read/modify/write operations and the first-enable behavior, at the Wire bus.
class ReaderClock {
  uint8_t started = 0;
  bool pllFixed = false;

  static void unsupported() __attribute__((error("Use the full Si5351 driver for variable clocks")));

  static void writeReg(uint8_t reg, uint8_t value) {
    readerBus.beginTransmission(SI5351_BUS_BASE_ADDR);
    readerBus.write(reg);
    readerBus.write(value);
    readerBus.endTransmission();
  }

  static uint8_t readReg(uint8_t reg) {
    readerBus.beginTransmission(SI5351_BUS_BASE_ADDR);
    readerBus.write(reg);
    readerBus.endTransmission();
#if defined(PC136_READER_BUS)
    return readerBus.readRegByte(SI5351_BUS_BASE_ADDR);
#else
    readerBus.requestFrom(uint8_t(SI5351_BUS_BASE_ADDR), uint8_t(1));
    uint8_t result = 0;
    while (readerBus.available()) result = readerBus.read();
    return result;
#endif
  }

  static void modify(uint8_t reg, uint8_t clear, uint8_t bits) {
    writeReg(reg, (readReg(reg) & ~clear) | bits);
  }

  // Compute the 8 parameter bytes at compile time. Etherkit truncates the
  // fractional numerator *before* scaling by 128, even for fractional MHz.
  template<uint64_t Source, uint64_t Divisor>
  static const uint8_t* parameters() {
    constexpr uint32_t a = Source / Divisor;
    constexpr uint32_t b = ((Source % Divisor) * RFRAC_DENOM) / Divisor;
    constexpr uint32_t c = b ? RFRAC_DENOM : 1;
    constexpr uint32_t p1 = 128UL * a + 128UL * b / c - 512UL;
    constexpr uint32_t p2 = 128UL * b % c;
    static const uint8_t data[8] PROGMEM = {
      uint8_t(c >> 8), uint8_t(c), uint8_t(p1 >> 16), uint8_t(p1 >> 8),
      uint8_t(p1), uint8_t(((c >> 12) & 0xf0) | (p2 >> 16)), uint8_t(p2 >> 8), uint8_t(p2)
    };
    return data;
  }

  static void writeBlock(uint8_t reg, const uint8_t* data, uint8_t preserved) {
    readerBus.beginTransmission(SI5351_BUS_BASE_ADDR);
    readerBus.write(reg);
    for (uint8_t i = 0; i < 8; ++i) {
      uint8_t v = pgm_read_byte(data + i);
      if (i == 2) v |= preserved;
      readerBus.write(v);
    }
    readerBus.endTransmission();
  }

  static void programPll(uint8_t reg, bool fixed) {
    // The original zero-initialized PLLs clamp to 600 MHz on the two
    // set_correction passes of the first init. Later inits start at 800 MHz.
    writeBlock(reg, fixed ? parameters<800000000UL, 25000000UL>()
                          : parameters<600000000UL, 25000000UL>(), 0);
  }

  void programOutput(uint8_t clk, const uint8_t* data) __attribute__((noinline)) {
    const uint8_t mask = 1U << clk;
    if (!(started & mask)) {
      output_enable(clk, 1);
      started |= mask;
    }
    const uint8_t reg = SI5351_CLK0_PARAMETERS + 8 * clk;
    writeBlock(reg, data, readReg(reg + 2) & 0xfc);
    modify(SI5351_CLK0_CTRL + clk, SI5351_CLK_INTEGER_MODE, 0);
    modify(reg + 2, 0x7c, 0);  // R divider 1, no DIVBY4
  }

  bool initialize(uint8_t load) {
    readerBus.begin();
    readerBus.beginTransmission(SI5351_BUS_BASE_ADDR);
    if (readerBus.endTransmission()) return false;
    while (readReg(SI5351_DEVICE_STATUS) & SI5351_STATUS_SYS_INIT) {}
    writeReg(SI5351_CRYSTAL_LOAD, (load & SI5351_CRYSTAL_LOAD_MASK) | 0x12);
    for (uint8_t i = 0; i < 2; ++i) {
      programPll(SI5351_PLLA_PARAMETERS, pllFixed);
      programPll(SI5351_PLLB_PARAMETERS, pllFixed);
    }
    for (uint8_t i = 0; i < 8; ++i) writeReg(SI5351_CLK0_CTRL + i, 0x80);
    for (uint8_t i = 0; i < 8; ++i) writeReg(SI5351_CLK0_CTRL + i, 0x0c);
    set_pll(SI5351_PLL_FIXED, SI5351_PLLA);
    set_pll(SI5351_PLL_FIXED, SI5351_PLLB);
    for (uint8_t i = 0; i < 8; ++i)
      modify(SI5351_CLK0_CTRL + i, SI5351_CLK_PLL_SELECT, i < 6 ? 0 : SI5351_CLK_PLL_SELECT);
    for (uint8_t i = 0; i < 3; ++i) writeReg(SI5351_VXCO_PARAMETERS_LOW + i, 0);
    writeReg(SI5351_PLL_RESET, SI5351_PLL_RESET_A);
    writeReg(SI5351_PLL_RESET, SI5351_PLL_RESET_B);
    for (uint8_t i = 0; i < 8; ++i) output_enable(i, 0);
    started = 0;
    return true;
  }

public:
  inline __attribute__((always_inline)) bool init(uint8_t load, uint32_t xo, int32_t correction) {
    if (xo || correction) unsupported();
    return initialize(load);
  }

  inline __attribute__((always_inline)) void set_pll(uint64_t freq, si5351_pll pll) {
    if (freq != SI5351_PLL_FIXED) unsupported();
    programPll(pll == SI5351_PLLA ? SI5351_PLLA_PARAMETERS : SI5351_PLLB_PARAMETERS, true);
    pllFixed = true;
  }

  void output_enable(uint8_t clk, uint8_t enable) {
    const uint8_t mask = 1U << clk;
    modify(SI5351_OUTPUT_ENABLE_CTRL, mask, enable ? 0 : mask);
  }

  void update_status() {
    // Only the calibration build consumes the status fields.
    readReg(SI5351_DEVICE_STATUS);
    readReg(SI5351_INTERRUPT_STATUS);
  }

  // Each caller supplies literals in centi-Hz. Only the requested preset is
  // instantiated in the final link. Reject unreviewed clocks at build time.
  inline __attribute__((always_inline)) void set_freq(uint64_t freq, si5351_clock clk) {
    if (clk > SI5351_CLK2) unsupported();
    const uint8_t* data;
    switch (freq) {
#define READER_CLOCK_PRESET(f) case f: data = parameters<SI5351_PLL_FIXED, f>(); break
      READER_CLOCK_PRESET(100000000ULL);
      READER_CLOCK_PRESET(200000000ULL);
      READER_CLOCK_PRESET(307200000ULL);
      READER_CLOCK_PRESET(357954500ULL);
      READER_CLOCK_PRESET(400000000ULL);
      READER_CLOCK_PRESET(1073863500ULL);
      READER_CLOCK_PRESET(2147727200ULL);
      READER_CLOCK_PRESET(5369317500ULL);
#undef READER_CLOCK_PRESET
      default: unsupported(); return;
    }
    programOutput(clk, data);
  }
};
#else
using ReaderClock = Si5351;
#endif
