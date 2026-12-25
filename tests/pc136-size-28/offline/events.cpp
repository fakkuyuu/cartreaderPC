#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <algorithm>
using __FlashStringHelper=char;
#define F(x) x
#define SD_SHARED_FLASH(x) #x
std::string console, filelog;
struct {
  void print(const char* s) {console+=s;}
  void print(char v) {console+=v;}
  void print(uint32_t v) {console+=std::to_string(v);}
  template<class T> void println(T v) {print(v);console+="\r\n";}
} PcConsole;
struct FsFile {
  std::string data;
  uint32_t pos;
  int32_t delta;
  int seeks;
  int available() {return pos>=data.size()?0:int(data.size()-pos);}
  int read() {return available()?int(data[pos++]):-1;}
  int read(char* out,int n) {
    n=std::min(n,available());
    if(n) memcpy(out,data.data()+pos,n);
    pos+=n;
    return n;
  }
  uint32_t curPosition() {return pos;}
  bool seekCur(int32_t by) {pos+=by;delta=by;++seeks;return pos<=data.size();}
  void println(const char* s) {filelog+=s;filelog+="\r\n";}
} myFile;
namespace PcLink {
  bool connected() {return true;}
  bool usingPcStorage() {return false;}
}
uint32_t micros() {return 19;}
char cartID[8];
void statusLED(bool) {}
#include "helpers.h"

int main() {
  for(uint32_t i=0;i<=65535;++i) {
    char b[7],w[7],expected[7];
    memset(b,'!',sizeof(b));
    memset(w,'!',sizeof(w));
    formatWordHex(w+1,i);
    formatByteHex(b+1,i);
    snprintf(expected,sizeof(expected),"%04X",unsigned(i));
    assert(!strcmp(w+1,expected) && w[6]=='!' && w[0]=='!');
    assert(!strcmp(b+1,expected+2) && b[4]=='!' && b[0]=='!');
    strcpy(cartID,expected);
    for(const char* id:{"2201","8813","2301","3901","2101","2100","7E7E","1240"})
      assert(matchesReproId_N64(id)==(!strcmp(id,expected)));
  }
  for(const char* text:{"","210","21000","CONF","7e7e"}) {
    strcpy(cartID,text);
    assert(!matchesReproId_N64("2100") && !matchesReproId_N64("7E7E"));
  }
  for(const char* text:{"","a","abc\r\nxy\r\n","\r\n\r\n","test\r","abc\nd\r\n","abcdef\r\nXYZ"}) {
    for(int n=1;n<50;++n) {
      myFile.data=text;
      myFile.pos=0;
      FsFile ref=myFile;
      char a[52],b[52];
      memset(a,'!',sizeof(a));
      memset(b,'!',sizeof(b));
      get_line(a,&ref,n);
      readCurrentDbLine(b,n);
      assert(!memcmp(a,b,sizeof(a)) && currentFilePosition()==ref.pos);
      skip_line(&ref);
      skipCurrentDbLine();
      assert(currentFilePosition()==ref.pos && availableInCurrentFile()==ref.available());
    }
  }
  for(int32_t offset:{INT32_MIN,-36,-1,0,1,4,512,INT32_MAX}) {
    myFile.pos=42;
    myFile.seeks=0;
    seekCurrentRelative(offset);
    assert(myFile.seeks==1 && myFile.delta==offset && currentFilePosition()==42U+offset);
  }
  pcPrintFlash(F("[SD] mkdir failed path="));
  pcMenuRamLine("/subdir");
  assert(console=="[SD] mkdir failed path=/subdir\r\n");
  console.clear();
  writeReportLine("OK");
  assert(filelog=="OK\r\n" && console.empty());
  for(int flags=0;flags<256;++flags) {
    std::string expected;
    for(int mode=0;mode<2;++mode) {
      console.clear();
      (mode?current::sdHostBegin:old::sdHostBegin)(1+(flags&1));
      auto set=[&](uint32_t& written,bool& verified,uint8_t& table,bool& failed){
        written=(flags&2)?511:512; verified=flags&4; table=(flags>>3)%3; failed=flags&32;
      };
      if(mode) set(current::sdHost.written,current::sdHost.verified,current::sdHost.crcTable,current::sdHost.failed);
      else set(old::sdHost.written,old::sdHost.verified,old::sdHost.crcTable,old::sdHost.failed);
      (mode?current::sdHostFileClosed:old::sdHostFileClosed)(UINT32_MAX-5,(flags&64)?0:512,flags&128);
      (mode?current::sdHostFinish:old::sdHostFinish)();
      if(mode) assert(console==expected);
      else expected=console;
    }
  }
  puts("PASS 65536 hex values, N64 IDs, 343 DB lines, 8 offsets, report and 256 SD logs");
}
