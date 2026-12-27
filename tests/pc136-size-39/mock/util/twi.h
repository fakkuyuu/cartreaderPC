// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cassert>
#include <stdint.h>

// Feed the production register accesses into the existing OLED and Si5351
// reference traces. Check START, addressing, direction, STOP and the final
// read NACK separately, including waits for TWINT and TWSTO.
#define F_CPU 16000000UL
#define _BV(n) (1U << (n))
enum { SDA = 20, SCL = 21, HIGH = 1, TWPS0 = 0, TWPS1 = 1, TWEN = 2,
       TWSTO = 4, TWSTA = 5, TWINT = 7, TW_READ = 1,
       TW_START = 8, TW_REP_START = 16, TW_MT_SLA_ACK = 24, TW_MT_SLA_NACK = 32,
       TW_MT_DATA_ACK = 40, TW_MT_DATA_NACK = 48, TW_MT_ARB_LOST = 56,
       TW_MR_SLA_ACK = 64, TW_MR_SLA_NACK = 72, TW_MR_DATA_NACK = 88 };
static uint8_t TWSR = 3, TWDR, TW_STATUS, pullups, rate;
static bool loseBus, rejectData;
static void digitalWrite(int pin, int level) {
  assert(pin == (pullups == 0 ? SDA : SCL) && level == HIGH);
  ++pullups;
}
static struct Rate {
  void operator=(uint8_t n) {
    assert(!(TWSR & 3));
    rate = n;
#ifdef TEST_OLED
    if (n == 12) Wire.setClock(400000UL);
    else
#endif
    assert(n == 72);
  }
} TWBR;

static struct Control {
  enum State { Idle, Address, Writing, Reading, End } state = Idle;
  unsigned waits = 0, stops = 0, releases = 0;
  bool stopping = false;
  operator uint8_t() {
    if (waits) {
      --waits;
      return stopping ? _BV(TWSTO) : 0;
    }
    return stopping ? 0 : _BV(TWINT);
  }
  void operator=(uint8_t value) {
    assert(!waits);
    constexpr uint8_t run = _BV(TWEN) | _BV(TWINT);
    if (value == _BV(TWEN)) {
      assert(state == Idle && rate == 72 && pullups == 2);
      pullups = 0;
      Wire.begin();
      return;
    }
    if (TW_STATUS == TW_MT_ARB_LOST && state == Address) {
      assert(value == run);
      state = Idle;
      ++releases;
      return;
    }
    waits = 2;
    stopping = value == (run | _BV(TWSTO));
    if (stopping) {
      assert(state == Writing || state == End);
      if (state == Writing) Wire.endTransmission();
      state = Idle;
      ++stops;
      return;
    }
    if (state == Idle) {
      assert(value == (run | _BV(TWSTA)));
      TW_STATUS = TW_START;
      state = Address;
      return;
    }
    assert(value == run);  // no TWIE, no TWEA, no second START
    if (state == Address) {
      if (loseBus) {
        TW_STATUS = TW_MT_ARB_LOST;
        return;
      }
#ifdef TEST_OLED
      assert(TWDR == 0x78 && rate == 12);
#else
      assert((TWDR >> 1) == 0x60 && rate == 72);
      if (TWDR & 1) {
        bool ok = Wire.requestFrom(TWDR >> 1, 1);
        TW_STATUS = ok ? TW_MR_SLA_ACK : TW_MR_SLA_NACK;
        state = ok ? Reading : End;
        return;
      }
#endif
      Wire.beginTransmission(TWDR >> 1);
      TW_STATUS = TW_MT_SLA_ACK;
#ifndef TEST_OLED
      if (Wire.absent) TW_STATUS = TW_MT_SLA_NACK;
#endif
      state = Writing;
    } else if (state == Writing) {
      assert(TW_STATUS == TW_MT_SLA_ACK || TW_STATUS == TW_MT_DATA_ACK);
      Wire.write(TWDR);
      TW_STATUS = rejectData ? TW_MT_DATA_NACK : TW_MT_DATA_ACK;
#ifndef TEST_OLED
    } else if (state == Reading) {
      TWDR = Wire.read();
      TW_STATUS = TW_MR_DATA_NACK;
      state = End;
#endif
    } else {
      assert(false);
    }
  }
} TWCR;
