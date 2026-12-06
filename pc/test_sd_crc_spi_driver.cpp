// SPDX-License-Identifier: GPL-3.0-or-later
// Host API/scope mock, not a test of the physical SPI peripheral.
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
struct SdSpiConfig {};
struct SdSpiBaseClass {
  virtual void activate() {}
  virtual void begin(SdSpiConfig)=0;
  virtual void deactivate() {}
  virtual void end() {}
  virtual uint8_t receive()=0;
  virtual uint8_t receive(uint8_t*, size_t)=0;
  virtual void send(uint8_t)=0;
  virtual void send(const uint8_t*, size_t)=0;
  virtual void setSckSpeed(uint32_t) {}
};
#define MSBFIRST 1
#define SPI_MODE0 0
#define SPIF 7
#define _BV(bit) (1U<<(bit))
static volatile uint8_t SPDR = 0, SPSR = 128;
struct SPISettings {
  uint32_t hz;
  SPISettings(uint32_t h=0, uint8_t=0, uint8_t=0) : hz(h) {}
};
static struct MockSPI {
  unsigned starts=0, ends=0, active=0, singles=0;
  uint32_t hz=0;
  uint8_t last=0;
  void begin() { ++starts; }
  void end() { ++ends; }
  void beginTransaction(SPISettings s) { ++active; hz=s.hz; }
  void endTransaction() { assert(active); --active; }
  uint8_t transfer(uint8_t value) { ++singles; last=value; return 0x5a; }
} SPI;
#include "SdCrcSpiDriver.h"
static unsigned asmCalls=0;
static uint32_t table[256];
extern "C" uint32_t sdSpiReceiveCrc512Avr(uint8_t* dst, uint32_t crc, const uint32_t* t) {
  assert(t == table);
  ++asmCalls;
  memset(dst, 0x42, 512);
  return crc ^ 0x12345678UL;
}
int main() {
  SdCrcSpiDriver driver;
  SdSpiBaseClass& spi=driver;
  uint8_t buffer[515];
  spi.setSckSpeed(400000);
  spi.begin(SdSpiConfig{});
  spi.activate();
  assert(SPI.starts==1 && SPI.hz==400000 && SPI.active==1);
  assert(spi.receive()==0x5a && SPI.last==255);
  spi.send(0x28);
  assert(SPI.last==0x28);
  spi.deactivate();
  spi.setSckSpeed(50000000);
  spi.activate();
  assert(SPI.hz==50000000);
  unsigned cases=0;
  const size_t sizes[]={0,1,16,511,512,513};
  for (bool fast : {false,true}) {
    driver.beginReadback(fast ? table : nullptr);
    unsigned expectedBlocks=0;
    for (size_t count : sizes) {
      const unsigned before=asmCalls;
      memset(buffer,0x33,sizeof(buffer));
      uint32_t crc=0xabcdef01UL;
      driver.prepareReadback(buffer+1,count,crc);
      assert(spi.receive(buffer+1,count)==0);
      const bool used=fast && count==512;
      assert(asmCalls==before+unsigned(used));
      assert(driver.takeReadback(buffer+1,count,crc)==used);
      assert(crc==(used ? (0xabcdef01UL ^ 0x12345678UL) : 0xabcdef01UL));
      expectedBlocks+=unsigned(used);
      assert(buffer[0]==0x33 && buffer[count+1]==0x33);
      for(size_t i=0;i<count;++i) assert(buffer[i+1]==(used?0x42:255));
      ++cases;
    }
    assert(driver.endReadback()==expectedBlocks);
    const unsigned before=asmCalls;
    assert(spi.receive(buffer+1,512)==0 && asmCalls==before);
    ++cases;
  }
  driver.beginReadback(table);
  driver.prepareReadback(buffer+1,512,0);
  spi.receive(buffer+1,512);
  spi.deactivate();
  spi.end();
  spi.begin(SdSpiConfig{});
  spi.activate();
  const unsigned before=asmCalls;
  spi.receive(buffer+1,512);
  assert(asmCalls==before && driver.endReadback()==0 && SPI.ends==1);
  const uint8_t tx[]={1,2,3};
  spi.send(tx,3); assert(SPDR==3);
  spi.send(tx,0); assert(SPDR==3);
  spi.deactivate(); spi.end();
  printf("PASS: %u driver scope/length cases, plus initialization, transactions and send checks\n", cases);
}
