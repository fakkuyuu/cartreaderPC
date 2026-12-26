// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "CompactState.h"

using byte = uint8_t;
using word = uint16_t;
using boolean = bool;
using __FlashStringHelper = char;
static std::string trace;
static void event(const char* name, unsigned long n) {
  trace += name;
  trace += std::to_string(n);
  trace += ';';
}
#define UI_SHARED(x) #x
#define UI_TEXT(x) x
#define FS(x) #x
#define F(x) x
#define STUB(f) void f(){trace += #f "|";}
#define PRINT(f) void f(const char* s){trace += #f; trace += s; trace += '|';}
#define lowByte(v) byte(v)
#define highByte(v) byte((v)>>8)
#define ENABLE_GLOBAL_LOG
#define pgm_read_byte(p) byte(*(p))
#define strncmp_P strncmp
#define strlcpy_P(d,s,n) snprintf(d,n,"%s",s)
namespace SharedFlashText { const char textPressButton[] = "Press Button..."; }
const char FSTRING_SELECT_FILE[] = "Select file";
static bool logging;
bool shouldWriteDisplayLog(){return logging;}
struct Log {PRINT(println)} myLog;
static unsigned long flashSize, fileSize, blank, sectorSize, bad, clockValue;
static word flashid, bufferSize;
static char filePath[32], flashid_str[5];
static byte sdBuffer[512], choice, flashromType;
static bool opened, erased;
enum {black_color, press_button_STR, DEC=10, menuOptionsFLASH8=11, menuOptionsFLASH16=11, menuOptionsEprom=12};
PRINT(print_Msg) PRINT(print_Error) PRINT(printLineAndRefresh) PRINT(clearAndPrintFlashLine)
PRINT(clearAndRefreshFlashLine) PRINT(fileBrowser)
STUB(resetFlash8) STUB(resetFlash16) STUB(appendSelectedFilePath) STUB(display_Clear)
STUB(printEmptyRamLine) STUB(display_Update) STUB(clearAndUpdateDisplay) STUB(printBlankLine)
STUB(blankLineAndUpdate) STUB(promptAndWaitForButton) STUB(updateDisplayAndWait) STUB(wait)
STUB(readOnlyMode) STUB(resetArduino) STUB(changeToStorageRoot) STUB(closeCurrentFile)
STUB(idFlash16) STUB(eraseFlash16) STUB(eraseFlash29F032) STUB(eraseFlash29F1610)
STUB(eraseFlash28FXXX) STUB(writeFlash29F032) STUB(writeFlash29F1601) STUB(writeFlash29F1610)
STUB(writeFlash29LV640) STUB(writeFlash29F800) STUB(writeFlash28FXXX) STUB(writeFlash16)
STUB(writeFlash16_29F1601) STUB(writeFlash16_29LV640) STUB(write_Eprom) STUB(verifyFlash)
STUB(blinkLED) STUB(rewindCurrentFile) STUB(dataOut) STUB(dataIn8) STUB(dataIn)
void print_Msg(unsigned long n, int base=10){event("number",n);event("base",base);}
void print_STR(int n,byte b){event("str",n);event("line",b);}
void printFlash(int n){event("print",n);}
void rgbLed(int n){event("led",n);}
void writeFlash29GL(unsigned long n,word m){event("sector",n);event("buffer",m);}
void writeByte_Flash(unsigned long a,byte b){event("write",a);event("byte",b);}
void writeByteCommand_Flash(byte b){event("cmd",b);}
void writeByteCommandShift_Flash(byte b){event("shift",b);}
template<int N> void fixedDelayMs(){event("delay",N);}
unsigned long millis(){event("millis",clockValue);return clockValue+=1010;}
byte chooseFlashMenuOption(const char* s,int items,int n){event(s,items);event("count",n);return choice;}
void startProgressBar(uint32_t n){event("start",n);}
void draw_progressbar(uint32_t p,uint32_t n){event("progress",p);event("total",n);}
void createFolderAndOpenFile(const char* a,const char* b,const char* c,const char* d){
  assert(!b); trace+=a;trace+=c;trace+=d;
}
bool openVerifyFlashFile(){event("open",opened);return opened;}
word sample(unsigned long a){return erased ? 0xffff : word(0x1a3b+73*(a%256));}
byte readByte_Flash(unsigned long a){event("byte",a);return byte(sample(a)^(a==bad));}
word readWord_Flash(unsigned long a){event("word",a);return sample(a)^(a==bad);}
word readWord_Eprom(unsigned long a){event("eprom",a);return sample(a)^(a==bad);}
void readSdBufferBlock(){
  trace+="read";
  for(int i=0;i<256;++i){sdBuffer[2*i]=lowByte(sample(i));sdBuffer[2*i+1]=highByte(sample(i));}
}
void writeSdBufferBlock(){trace.append(reinterpret_cast<char*>(sdBuffer),512);}
namespace before {
unsigned long time;
#include "before.h"
}
namespace after {
unsigned long time;
#include "after.h"
}

static unsigned cases;
static void compare(void (*a)(),void (*b)(),word id,unsigned long size) {
  auto run=[&](void (*fn)()){
    trace.clear();memset(sdBuffer,0,sizeof sdBuffer);
    clockValue=99;before::time=after::time=0;blank=13;
    fileSize=flashSize=size;sectorSize=1024;bufferSize=32;
    flashid=id;strcpy(flashid_str,"test");strcpy(filePath,"file");
    fn();
    trace+=filePath;trace+=flashid_str;event("id",flashid);event("blank",blank);
    event("time",fn==a ? before::time : after::time);
    return trace;
  };
  const auto expected=run(a);
  assert(run(b)==expected);++cases;
}

int main(){
  choice=3;flashromType=2;opened=false;
  for(unsigned i=0;i<=65535;++i){
    compare(before::flashromMenu8,after::flashromMenu8,i,0);
    compare(before::flashromMenu16,after::flashromMenu16,i,0);
  }
  for(choice=0;choice<=7;++choice)for(flashromType=0;flashromType<4;++flashromType)
    for(bool ok:{false,true})for(bool empty:{false,true})
      for(unsigned size:{0u,1u,2u,511u,512u,513u,514u,1024u})
        for(unsigned offset:{0u,255u,256u,511u,1024u}){
          opened=ok;erased=empty;bad=offset;
          compare(before::flashromMenu8,after::flashromMenu8,0xc2fc,size);
          compare(before::flashromMenu16,after::flashromMenu16,0xc2fc,size);
          compare(before::epromMenu,after::epromMenu,0xc2fc,size);
        }
  compare(before::idFlash39SF040,after::idFlash39SF040,0,0);
  compare(before::readFlash,after::readFlash,0,25601);
  for(auto prefix:{"Press Button...","Select file"})for(bool log:{true,false}){
    logging=log;
    for(size_t n=0;n<=strlen(prefix);++n)for(auto suffix:{"","?"," extended"}){
      std::string s=std::string(prefix,n)+suffix;
      trace.clear();before::println_Msg(s.c_str());const auto expected=trace;
      trace.clear();after::println_Msg(s.c_str());assert(trace==expected);++cases;
    }
  }
  for(unsigned mb:{2u,4u,6u,8u})for(unsigned start:{0u,2u,4u,6u})for(int delta:{-512,0,512})
    for(byte chip:{1,2})for(byte count:{1,2})for(bool rev:{false,true}){
      auto run=[&](unsigned long (*wrap)(unsigned long,byte,byte,bool)){
        trace.clear();fileSize=mb<<20;
        event("addr",wrap((start<<20)+delta,chip,count,rev));event("size",fileSize);return trace;
      };
      auto expected=run(before::wrap_verifyFlash);
      assert(run(before::wrap_writeCFI_Flash)==expected);
      assert(run(after::wrap_verifyFlash)==expected);
      assert(run(after::wrap_writeCFI_Flash)==expected);
      ++cases;
    }
  printf("PASS %u programmer, menu, block, ExROM and log comparisons\n",cases);
}
