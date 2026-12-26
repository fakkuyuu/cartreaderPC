// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "CompactState.h"
#include "hex.h"
using byte = uint8_t;
using word = uint16_t;
using boolean = bool;

static void formatWordHex(char* p, word n) { formatFixedHex(p,n,4); }
static void formatByteHex(char* p, byte n) { formatFixedHex(p,n,2); }
static std::string trace;
static void event(const char* name, unsigned long n) {
  trace += name;
  trace += std::to_string(n);
  trace += ';';
}
#define UI_SHARED(x) #x
#define UI_TEXT(x) x
#define F(x) x
#define FS(x) #x
#define press_button_STR "prompt"
#define STUB(f) void f(){ trace += #f "|"; }
#define PRINT(f) void f(const char* s){ trace += #f; trace += s; trace += '|'; }
PRINT(print_Msg) PRINT(println_Msg) PRINT(print_Error) PRINT(print_FatalError) PRINT(clearAndPrintFlashLine)
STUB(idFlash28FXXX) STUB(idFlash16) STUB(resetFlash16) STUB(resetFlash8)
STUB(idFlash29F032) STUB(idFlash29F1610) STUB(idFlash39SF040)
STUB(clearAndUpdateDisplay) STUB(printBlankLine) STUB(printEmptyRamLine) STUB(printPressButtonPrompt)
STUB(display_Update) STUB(updateDisplayAndWait) STUB(resetArduino) STUB(display_Clear)
STUB(rewindCurrentFile) STUB(dataOut) STUB(dataIn8)
static word flashid, bufferSize;
static uint32_t fileSize, flashSize, flashBanks, sectorSize;
static byte flashromType, secondID, extra, probe[9], pos;
static bool flashX16Mode, flashSwitchLastBits, querying;
static char flashid_str[5],vendorID[5];
struct File { void seekSet(uint32_t n){event("seek",n);} } myFile;
void print_STR(const char* s,byte n){event(s,n);}
template<int N> void fixedDelayMs(){event("delay",N);}
void startCFIMode_Flash(bool wide){event("mode",wide);}
void writeByteCompensated_Flash(unsigned a,byte b){event("command",a);event("data",b);}
byte readByteCompensated_Flash(unsigned a){event("compensated",a);return 18;}
byte selectFlashtype(byte n){event("select",n);return n+1;}
byte readByte_Flash(unsigned a){
  event("byte",a);
  if(querying){assert(pos<9);return probe[pos++];}
  return a==28 ? extra : static_cast<byte>(a+flashid);
}
word readWord_Flash(unsigned a){event("word",a);return a+flashid;}
word readWord_Eprom(unsigned a){event("eprom",a);return a+flashid;}
namespace before {
#include "before.h"
}
namespace after {
#include "after.h"
}

static unsigned cases;
template<class F,class G> void compare(F oldFn,G newFn){
  auto run=[](void (*fn)()){
    trace.clear();
    secondID=1; flashromType=7; pos=0;
    flashX16Mode=true; flashSwitchLastBits=false;
    flashBanks=13; flashSize=123456; sectorSize=19; bufferSize=8;
    formatWordHex(flashid_str,flashid); strcpy(vendorID,"test");
    fn();
    event("size",flashSize);event("type",flashromType);event("second",secondID);
    event("banks",flashBanks);event("sector",sectorSize);event("buffer",bufferSize);
    event("wide",flashX16Mode);event("swap",flashSwitchLastBits);event("id",flashid);
    trace += flashid_str;trace += vendorID;
    return trace;
  };
  const word id=flashid;
  const std::string expected=run(oldFn);
  flashid=id;
  assert(run(newFn)==expected);
  flashid=id;
  ++cases;
}

int main(){
  for(unsigned i=0;i<65536;++i){
    flashid=i;
    compare(before::id_Flash8,after::id_Flash8);
    compare(before::id_Flash16,after::id_Flash16);
    if(i%257==0){
      compare([]{before::printFlash(40);},[]{after::printFlash(40);});
      compare([]{before::printFlash16(40);},[]{after::printFlash16(40);});
      compare([]{before::print_Eprom(40);},[]{after::print_Eprom(40);});
    }
  }
  flashid=0x017e;
  for(unsigned n=0;n<256;n++){extra=n;compare(before::id_Flash8,after::id_Flash8);}
  querying=true;
  // Include both argument evaluation orders, malformed signatures and both retry outcomes.
  const char* values[]={"QRY","RQZ","YRQ","ZQR","QQQ","xxx"};
  for(auto a:values)for(auto b:values)for(auto c:values){
    memcpy(probe,a,3);memcpy(probe+3,b,3);memcpy(probe+6,c,3);
    compare(before::identifyCFI_Flash,after::identifyCFI_Flash);
  }
  for(byte total=0;total<=5;++total)for(byte chip=0;chip<=6;++chip)
    for(bool swap:{false,true})for(uint32_t capacity:{2097152U,4194304U,8388608U,16777216U})
      for(uint32_t start=0;start<=8388608;start+=1048576)for(int delta=-1;delta<=1;delta++){
        auto run=[&](void (*fn)(byte,byte,bool)){
          trace.clear();fileSize=start+delta;flashSize=capacity;
          fn(chip,total,swap);event("length",fileSize);
          return trace;
        };
        auto expected=run(before::adjustFileSizeOffset);
        assert(run(after::adjustFileSizeOffset)==expected);
        ++cases;
      }
  printf("PASS %u ID, CFI, display and chip offset comparisons\n",cases);
}
