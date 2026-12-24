// This test runs on a host and does not issue any cartridge commands.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cassert>
#include <vector>
#include <array>
using byte = uint8_t;
using word = uint16_t;
using Event = std::array<unsigned,4>;
static std::vector<Event> events;
void event(unsigned op,unsigned a=0,unsigned b=0,unsigned c=0) {
  events.push_back({op,a,b,c});
}
static int romType, foldern=42;
static word flashid;
static char flashid_str[5], fileName[40];
static int pattern;
void controlOut_SFM(){ event(1); }
void controlIn_SFM(){ event(2); }
void dataOut(){ event(3); }
void dataIn(){ event(4); }
void writeBank_SFM(byte bank,word addr,byte data){ event(5,bank,addr,data); }
byte readBank_SFM(byte bank,word addr){
  byte data = pattern==0 ? 255 : pattern==1 ? (bank^addr^(addr>>8)) : (bank==0xe0 && addr==0xffff ? 0 : 255);
  event(6,bank,addr,data);
  return data;
}
#define HEX 16
#define F(x) (x)
#define FS(x) "saved"
#define PSTR(x) (x)
#define formatText_P snprintf
void itoa(int v,char *dst,int){ std::sprintf(dst,"%x",v); }
void display_Clear(){ event(7); }
void display_Update(){ event(8); }
void print_Msg(int a,int b){ event(9,a,b); }
void println_Msg(int a,int b){ event(10,a,b); }
void print_Msg(const char* s){ event(11); while(*s) event(12,*s++); }
void printEmptyRamLine(){ event(13); }
void loadDumpFolderNumber(){ event(14); }
void advanceDumpFolderNumber(){ event(15); }
void closeCurrentFile(){ event(16); }
void showFileNameAndUpdate(){ event(17); print_Msg(fileName); }
void fatalSdError(){ assert(false); }
bool openNamedOutputFile(){ event(18); return true; }
struct Volume {
  void mkdir(const char*,bool){ event(19); }
  void chdir(const char*){ event(20); }
} sd;
struct File { void write(byte b){ event(21,b); } } myFile;
struct __FlashStringHelper { unsigned id; };
struct Console {
  void print(const __FlashStringHelper* p){ event(22,p->id); }
  void println(const __FlashStringHelper* p){ event(23,p->id); }
} PcConsole;
static byte sdBuffer[512];
static uint32_t address, blockStart;
static std::vector<word> changes;
byte payload(word addr){ return (addr >> 8) ^ addr; }
byte readData_MSX(word addr){
  assert(address<65536 && addr==address);
  ++address;
  return payload(addr);
}
void writeSdBufferBlock(){
  assert(address==blockStart+512);
  for(unsigned i=0;i<512;i++) assert(sdBuffer[i]==payload(blockStart+i));
  blockStart=address;
}
void writeData_MSX(word reg,byte bank){
  changes.push_back(reg);
  changes.push_back(bank);
  assert(blockStart==address);
  address=blockStart=(reg==0x7ffe || reg==0x7ff7) ? 0x4000 : 0x8000;
}
#include "selected.h"

template<class A, class B> void same(A old, B now) {
  auto trace=[](auto fn){
    events.clear();
    flashid=0;
    flashid_str[0]=fileName[0]=0;
    fn();
    event(24,flashid);
    print_Msg(flashid_str);
    return events;
  };
  auto before=trace(old);
  auto after=trace(now);
  assert(before==after);
}

int main(){
  const __FlashStringHelper first{1}, second{2};
  same([&]{PcConsole.print(&first);PcConsole.println(&second);},
       [&]{pcPrintFlash(&first);pcPrintlnFlash(&second);});
  unsigned cases=0;
  for(int mode : {0,1,2}) for(int data : {0,1,2}) {
    pattern=data;
    romType=mode;
    for(byte b : {0xc0,0xe0}) {
      same([&]{original::resetFlash_SFM(b);},[&]{candidate::resetFlash_SFM(b);});
      same([&]{original::idFlash_SFM(b);},[&]{candidate::idFlash_SFM(b);});
      same([&]{original::readSectorProtection_SFM(b);},[&]{candidate::readSectorProtection_SFM(b);});
      for(byte c : {0xe0,0x99})
        same([&]{original::prepareSfmPageBufferP52(b,c);},[&]{candidate::prepareSfmPageBufferP52(b,c);});
      cases+=5;
    }
    same(original::printMapping,candidate::printMapping);
    same(original::readMapping,candidate::readMapping);
    same([]{event(25,original::blankcheckMapping_SFM());},[]{event(25,candidate::blankcheckMapping_SFM());});
    cases+=3;
  }
  std::printf("PASS %u SFM operation traces and both PC text overloads\n",cases);
  unsigned windows=0;
  for(unsigned a=0;a<=65536;a+=512) for(unsigned b=a;b<=65536;b+=512) {
    address=blockStart=a;
    original::readSegment_MSX(a,b);
    assert(address==b && blockStart==b);
    address=blockStart=a;
    candidate::readSegment_MSX(a,b);
    assert(address==b && blockStart==b);
    ++windows;
  }
  for(auto p: {Event{0x4045,1,3,0x8000}, Event{0x7ffe,0,4,0x4000},
               Event{0x7ff7,0,4,0x4000}, Event{0x7000,0,23,0x8000}, Event{0,0,8,0x8000}}){
    auto trace=[&](auto fn){
      changes.clear();
      address=blockStart=0;
      fn(p[0],p[1],p[2],p[3]);
      assert(address==p[3]+0x4000 && address==blockStart && changes.size()==2*p[2]);
      return changes;
    };
    auto before=trace(original::readMappedBanksR89_MSX);
    auto after=trace(candidate::readMappedBanksR89_MSX);
    assert(before==after);
  }
  std::printf("PASS %u aligned MSX windows and five bank selections\n",windows);
}
