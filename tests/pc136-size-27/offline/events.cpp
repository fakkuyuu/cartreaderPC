#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <initializer_list>

struct {
  std::string out;
  void print(char value) { out+=value; }
  void print(uint16_t value) { out+=std::to_string(value); }
  void println(const char* value) { out+=value; out+="\r\n"; }
} PcConsole;
std::string logbook;
int foldern, stored;
char fileName[100];
void EEPROM_writeAnything(int offset,int number) {
  assert(offset==0);
  stored=number;
  logbook+='W';
}
void loadDumpFolderNumber() {
  foldern=stored;
  logbook+='L';
}
int formatNumberedName(const char* fmt,int n) {
  logbook+='F';
  return snprintf(fileName,sizeof(fileName),fmt,n);
}
bool ok;
struct {
  bool mkdir(const char* dir,bool parents) {
    assert(!strcmp(dir,"NP") && parents);
    logbook+='M';
    return ok;
  }
  bool chdir(const char* dir) {
    assert(!strcmp(dir,"NP"));
    logbook+='C';
    return ok;
  }
} sd;
#include "operations.h"

int main() {
  for(int i=0;i<65536;i++) {
    PcConsole.out.clear();
    pcMenuChar('\t');
    pcMenuNumber(uint16_t(i));
    pcMenuChar('=');
    pcMenuRamLine("title");
    assert(PcConsole.out=="\t"+std::to_string(i)+"=title\r\n");
    foldern=i-32768;
    nextSaveFolderNumber(foldern);
    assert(foldern==(i==65535?0:i-32767));
    assert(logbook.empty());
  }
  for(unsigned long v : {0UL,1UL,255UL,256UL,65535UL,65536UL,0x80000000UL,0xffffffffUL}) {
    unsigned long data[]={17,v,29};
    resetVerifyCount(data[1]);
    assert(data[0]==17 && data[1]==0 && data[2]==29);
  }
  for(bool success : {false,true}) {
    ok=success;
    for(int n : {-32768,-1,0,9,10,999,1000,32766}) {
      for(const char* extension : {".bin",".map"}) {
        for(const char* fmt : {"SFM%d","GBM%d"}) {
          stored=n;
          foldern=-2;
          logbook.clear();
          prepareNpDump(fmt,extension);
          std::string expected=std::string(fmt,3)+std::to_string(n)+extension;
          assert(expected==fileName && stored==n+1 && foldern==stored);
          assert(logbook=="LFMCW");
        }
      }
    }
  }
  puts("R27 console and wrapped folder numbers 65536, counters 8, NP operations 64 OK");
}
