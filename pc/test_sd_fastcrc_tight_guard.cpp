// SPDX-License-Identifier: GPL-3.0-or-later
// Live-SPI condition and exact-pointer callback API mock (not wire timing).
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define HW3 1
struct SdSpiConfig {};
struct SdSpiBaseClass {
  virtual void setSckSpeed(uint32_t)=0;
  virtual void begin(SdSpiConfig)=0;
  virtual void end()=0;
  virtual void activate()=0;
  virtual void deactivate()=0;
  virtual uint8_t receive()=0;
  virtual uint8_t receive(uint8_t*,size_t)=0;
  virtual void send(uint8_t)=0;
  virtual void send(const uint8_t*,size_t)=0;
};
#define MSBFIRST 1
#define SPI_MODE0 0
#define SPIF 7
#define _BV(bit) (1U<<(bit))
static volatile uint8_t SPDR=0,SPSR=128,SPCR=0;
struct SPISettings { SPISettings(uint32_t=0,uint8_t=0,uint8_t=0) {} };
static struct MockSPI {
  void begin() {}
  void end() {}
  void beginTransaction(SPISettings) {}
  void endTransaction() {}
  uint8_t transfer(uint8_t v) { return v; }
} SPI;
#include "SdCrcSpiDriver.h"
extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t*,uint32_t c,const uint32_t*) { return c; }
static unsigned callbacks=0;
static uint8_t src[512],dst[512],meta[512];
static void callback(const uint8_t* s,uint8_t* d,uint32_t a) {
  assert(s==src && d==dst && a==512);
  ++callbacks;
  memset(d,0x5a,512);
}
int main() {
  SdCrcSpiDriver driver;
  src[511]=0x9a;
  unsigned cases=0;
  for(unsigned tight=0;tight<2;++tight)
    for(unsigned control=0;control<256;++control)
      for(unsigned doubleSpeed=0;doubleSpeed<2;++doubleSpeed) {
        // Arm under valid registers; change live registers afterwards.
        SPCR=0x50;SPSR=129;
        driver.prepareWritePrefetch(src,dst,512,callback,tight);
        SPCR=control;SPSR=128|doubleSpeed;
        unsigned before=callbacks;
        memset(dst,0x33,512);
        driver.send(src,512);
        const bool expected=!OPTION_SD_FASTCRC_TIGHT || !tight || (control==0x50 && doubleSpeed);
        assert(callbacks==before+unsigned(expected));
        assert(driver.finishWritePrefetch(512)==expected);
        assert(dst[511]==(expected?0x5a:0x33));
        if(!expected) assert(SPDR==0x9a);
        ++cases;
      }
  SPCR=0x50;SPSR=129;
  driver.prepareWritePrefetch(src,dst,512,callback,true);
  unsigned before=callbacks;
  driver.send(meta,512);driver.send(src,511);
  assert(callbacks==before);
  driver.send(src,512);assert(callbacks==before+1);
  driver.send(src,512);assert(!driver.finishWritePrefetch(512));++cases;
  driver.prepareWritePrefetch(src,dst,512,callback,true);
  driver.send(src,512);assert(!driver.finishWritePrefetch(511));++cases;
  driver.prepareWritePrefetch(src,dst,512,callback,true);
  SPSR=128;driver.send(meta,512);SPSR=129;
  before=callbacks;driver.send(src,512);
  assert(driver.finishWritePrefetch(512)==!OPTION_SD_FASTCRC_TIGHT);
  assert(callbacks==before+unsigned(!OPTION_SD_FASTCRC_TIGHT));++cases;
  printf("PASS %u driver guard cases (option=%d)\n",cases,OPTION_SD_FASTCRC_TIGHT);
}
