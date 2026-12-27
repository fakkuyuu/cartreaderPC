// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Use only on the portable Mega2560 with the stock 16 MHz build, a
// fixed-frequency Si5351 and no other Wire clients. RTC and calibration
// builds keep Arduino Wire. HW3 uses the portable preset register definitions
// directly so Arduino does not pull in Wire just for its unused ISR.
#if (defined(HW3) || defined(HW5)) && defined(__AVR_ATmega2560__) && F_CPU == 16000000UL && \
    defined(__GNUC__) && __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(__clang__) && \
    defined(__OPTIMIZE__) && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && !defined(ENABLE_RTC) && \
    defined(PC_MENU) && defined(PC_DUAL_STORAGE) && SPI_DRIVER_SELECT == 3 && \
    !defined(OPTION_CLOCKGEN_CALIBRATION) && !defined(OPTION_CLOCKGEN_USE_CALIBRATION)
#if defined(HW3) && defined(ENABLE_OLED) && !defined(ENABLE_LCD) && \
    (!defined(TWI_FREQ) || TWI_FREQ == 100000L)
#define PC136_LOCAL_PRESETS
#include "ReaderClockRegisters.h"
#else
#include <si5351.h>
#endif
#if SI5351_XTAL_FREQ == 25000000 && SI5351_PLL_FIXED == 80000000000ULL && \
    SI5351_FREQ_MULT == 100 && RFRAC_DENOM == 1000000 && SI5351_CLKOUT_MIN_FREQ == 4000 && \
    (!defined(TWI_FREQ) || TWI_FREQ == 100000L)
#define PC136_READER_BUS
#endif
#endif

#ifndef PC136_LOCAL_PRESETS
#include <Wire.h>
#endif

#ifdef PC136_READER_BUS
#include <util/twi.h>

// The reader is the only I2C master. Both devices use blocking transfers
// ending in STOP and the Si5351 reads one register byte at a time. Poll
// TWINT with the TWI interrupt disabled. Leave all other interrupts alone.
class ReaderBus {
  uint8_t buffer[25];  // 1 control + 24 display bytes, or 1 register + 8 bytes
  uint8_t used, target;
  static constexpr uint8_t resume = _BV(TWEN) | _BV(TWINT);
  // The portable Wire defaults to blocking waits, including clock stretching.
  // Writing a one clears TWINT. Hardware sets it at the end of each phase.
  static uint8_t step(uint8_t control) {
    TWCR = control;
    while (!(TWCR & _BV(TWINT))) {}
    return TW_STATUS;
  }
  static uint8_t start(uint8_t address) {
    uint8_t status = step(resume | _BV(TWSTA));
    if (status != TW_START && status != TW_REP_START) return status;
    TWDR = address;
    return step(resume);
  }
  static void finish(uint8_t status) {
    if (status == TW_MT_ARB_LOST) {
      TWCR = resume;  // Release the lines without sending STOP.
    } else {
      TWCR = resume | _BV(TWSTO);
      while (TWCR & _BV(TWSTO)) {}
    }
  }

public:
  void begin() {
    digitalWrite(SDA, HIGH);
    digitalWrite(SCL, HIGH);
    TWSR &= ~(_BV(TWPS0) | _BV(TWPS1));
    setClock(100000UL);
    TWCR = _BV(TWEN);
  }

  void setClock(uint32_t hz) { TWBR = (F_CPU / hz - 16) / 2; }
  void beginTransmission(uint8_t address) {
    target = address;
    used = 0;
  }
  void write(uint8_t b) {
    if (used < sizeof(buffer)) buffer[used++] = b;
  }
  void write(const uint8_t* p, uint8_t n) {
    while (n--) write(*p++);
  }

  uint8_t endTransmission() {
    uint8_t status = start(target << 1);
    if (status == TW_MT_SLA_ACK) {
      for (uint8_t i = 0; i < used; ++i) {
        TWDR = buffer[i];
        status = step(resume);
        if (status != TW_MT_DATA_ACK) break;
      }
    }
    finish(status);
    if (status == TW_MT_SLA_ACK || status == TW_MT_DATA_ACK) return 0;
    return status == TW_MT_SLA_NACK ? 2 : status == TW_MT_DATA_NACK ? 3 : 4;
  }

  uint8_t readRegByte(uint8_t address) {
    uint8_t status = start((address << 1) | TW_READ);
    uint8_t value = 0;
    if (status == TW_MR_SLA_ACK) {
      status = step(resume);  // NACK the single, final byte.
      if (status == TW_MR_DATA_NACK) value = TWDR;
    }
    finish(status);
    return value;
  }
};
static ReaderBus readerBus;
#else
static auto& readerBus = Wire;
#endif
