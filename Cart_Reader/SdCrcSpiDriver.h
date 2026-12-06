// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Include after SdFat.h (SPI_DRIVER_SELECT=3) and SPI.h. The normal C
// receive/send loops below follow the SdFat AVR driver, copyright (c)
// 2011-2025 Bill Greiman, under the MIT license (notice below).
#include "SdCrcPipeline.h"
#include "SdWritePrefetch.h"
#include "SdFastCrcTightConfig.h"

class SdCrcSpiDriver : public SdSpiBaseClass {
  SPISettings settings;
  SdCrcPipeline pipeline;
  SdWritePrefetch writePrefetch;
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD)
  bool tightWritePrefetch = false;
#endif
 public:
  void setSckSpeed(uint32_t hz) override {
    settings = SPISettings(hz, MSBFIRST, SPI_MODE0);
  }
  void begin(SdSpiConfig) override { pipeline.begin(nullptr); writePrefetch.clear(); SPI.begin(); }
  void end() override { pipeline.begin(nullptr); writePrefetch.clear(); SPI.end(); }
  void activate() override { SPI.beginTransaction(settings); }
  void deactivate() override { SPI.endTransaction(); }

  void beginReadback(const uint32_t* table) { pipeline.begin(table); }
  void prepareReadback(uint8_t* dst, size_t count, uint32_t crc) {
    pipeline.prepare(dst, count, crc);
  }
  bool takeReadback(const uint8_t* data, size_t count, uint32_t& crc) {
    return pipeline.take(data, count, crc);
  }
  uint32_t endReadback(uint32_t* aligned = nullptr, uint8_t* spi = nullptr) { return pipeline.end(aligned, spi); }
  uint8_t receive() override { return SPI.transfer(0xff); }
  uint8_t receive(uint8_t* dst, size_t count) override {
    if (!count) return 0;
    if (pipeline.receive(dst, count)) return 0;
    // Preserve SdFat's original AVR C transfer loop outside the experiment.
    SPDR = 0xff;
    while (--count) {
      asm volatile("nop\n\tnop");
      while (!(SPSR & _BV(SPIF))) {}
      const uint8_t value = SPDR;
      SPDR = 0xff;
      *dst++ = value;
    }
    while (!(SPSR & _BV(SPIF))) {}
    *dst = SPDR;
    return 0;
  }
  void prepareWritePrefetch(const uint8_t* src, uint8_t* dst, uint32_t next,
                            SdWritePrefetchFn run, bool tight = false) {
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD)
    tightWritePrefetch = tight && src;
#else
    (void)tight;
#endif
    writePrefetch.arm(src, dst, next, run);
  }
  bool finishWritePrefetch(size_t written) {
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD)
    tightWritePrefetch = false;
#endif
    return writePrefetch.finish(written);
  }
  void send(uint8_t value) override { SPI.transfer(value); }
  void send(const uint8_t* src, size_t count) override {
    if (!count) return;
#if OPTION_SD_FASTCRC_TIGHT && defined(HW3) && !defined(ENABLE_LCD)
    // Test the live peripheral AFTER SdFat activates the transaction.
    // SPCR 0x50 = SPI enabled, master, MSB first, mode 0, no SPI IRQ,
    // SPR1:0=0; SPSR bit 0 (SPI2X) selects F_CPU/2. Otherwise invalidate
    // the candidate and let the regular writer/plain CRC handle it.
    if (tightWritePrefetch && (SPCR != 0x50 || !(SPSR & 1U))) {
      writePrefetch.clear();
      tightWritePrefetch = false;
    }
#endif
    if (writePrefetch.send(src, count)) return;
    SPDR = *src++;
    while (--count) {
      const uint8_t value = *src++;
      asm volatile("nop\n\tnop");
      while (!(SPSR & _BV(SPIF))) {}
      SPDR = value;
    }
    while (!(SPSR & _BV(SPIF))) {}
  }
};

/*
 * SdFat AVR driver portions: Copyright (c) 2011-2025 Bill Greiman
 * MIT License
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */
