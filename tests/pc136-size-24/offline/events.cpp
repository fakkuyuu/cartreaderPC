// Host test. No physical I/O.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using byte = uint8_t;
using word = uint16_t;
using Event = std::array<uint32_t,3>;
static std::vector<Event> events;
static word addrhi,addrlo,eepSize;
static byte eepType,eeptemp,eepbit[8],sdBuffer[512];
static unsigned samples,ackSamples,busySamples,delays;
static byte testValue;
static bool input;
void event(unsigned op,uint32_t address=0,uint32_t value=0) {
  events.push_back({op,address,value});
  assert(events.size()<2048);
}
void dataIn_MD(){ assert(!input); input=true; event(1); }
void dataOut_MD(){ input=false; event(2); }
void EepromInit(byte v){ event(3,0,v); }
void writeWord_SDA(unsigned long a,word v){ assert(!input); event(4,a,v); }
void writeWord_SCL(unsigned long a,word v){ assert(!input); event(5,a,v); }
void writeWord_CM(unsigned long a,word v){ assert(!input); event(6,a,v); }
void writeWord_MD(unsigned long a,word v){ assert(!input); event(7,a,v); }
void delayMicroseconds(unsigned us){
  assert(!input && us==4);
  ++delays;
  event(8,0,us);
}
word readWord_MD(unsigned long addr) {
  assert(input && addr==(eepType==5 ? 0x1c0000UL : 0x100000UL));
  const byte mask=eepType==1 ? 2 : (eepType>=4 ? 128 : 1);
  assert(samples<ackSamples+8);
  const bool high=samples<ackSamples ? (samples%(busySamples+1)<busySamples)
                                    : ((testValue>>(7-(samples-ackSamples)))&1);
  // The other bits stay high to detect incorrect status masks.
  const word v=high ? 0xffff : word(0xffff^mask);
  ++samples;
  event(9,addr,v);
  return v;
}
#include "selected.h"

using Transfer = void (*)(word);
std::vector<Event> trace(Transfer fn,word address,bool read) {
  const unsigned groups=eepSize<=0x80 ? (read ? 1 : 2) : (eepSize>0x800 ? 4 : 3);
  ackSamples=groups*(busySamples+1);
  samples=delays=0;
  input=false;
  events.clear();
  std::memset(sdBuffer,0xa5,sizeof sdBuffer);
  std::memset(eepbit,0xff,sizeof eepbit);
  sdBuffer[byte(address)]=read ? byte(~testValue) : testValue;
  addrhi=addrlo=eeptemp=0;
  fn(address);
  assert(!input && samples==ackSamples+(read ? 8 : 0) && delays==ackSamples);
  assert(sdBuffer[byte(address)]==testValue);
  return events;
}
int main(){
  unsigned count=0;
  for(byte type : {1,2,3,4,5}) for(word size : {128,256,512,1024,2048,8192})
    for(unsigned busy : {0,1,4}) for(unsigned v=0;v<256;++v) {
      eepType=type;
      eepSize=size;
      busySamples=busy;
      testValue=byte(v);
      word a=word((v*257U) % size);
      auto before=trace(original::readEepromByte,a,true);
      auto after=trace(candidate::readEepromByte,a,true);
      assert(before==after);
      before=trace(original::writeEepromByte,a,false);
      after=trace(candidate::writeEepromByte,a,false);
      assert(before==after);
      count+=2;
    }
  std::printf("PASS %u MD EEPROM traces\n",count);
  for(uint32_t hi : {0u,1u,0x7fffu,0x8000u,0xffffu})
    for(uint32_t lo=0;lo<65536;++lo)
      for(byte flags=0;flags<4;++flags)
        checkLed((hi<<16)|lo,flags&1,flags&2);
  std::puts("PASS 16 LED predicates over 1310720 input tuples");
}
