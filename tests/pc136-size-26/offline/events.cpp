#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "CompactText.h"

char fileName[100], folder[38], romName[22];
const int O_READ = 17;
int steps;
bool ok;
struct {
  bool open(const char* p, int mode) {
    assert(p==fileName && mode==O_READ);
    steps=10*steps+1;
    return ok;
  }
} myFile;
struct {
  bool mkdir(const char* p, bool parents) {
    assert(p==folder && parents);
    steps=10*steps+2;
    return ok;
  }
  bool chdir(const char* p) {
    assert(p==folder);
    steps=10*steps+3;
    return ok;
  }
} sd;
#define PROGMEM
#include "ConnectedReaderDisplay.h"
struct Panel {
  int ty, box;
  void setCursor(int x, int y) { assert(x==0); ty=y; }
  void drawBox(int x, int y, int w, int h) {
    assert(x==1 && w==3 && h==3);
    box=y;
  }
};
#ifdef ENABLE_LCD
ConnectedReaderDisplay<Panel,true> display;
#else
ConnectedReaderDisplay<Panel,false> display;
#endif
unsigned long number;
int events;
void print_Msg(unsigned long n) { ++events; number=n; }
void println_Msg(unsigned long n) { events+=3; number=n; }

#include "selected.h"

int main() {
  for(int i=0;i<256;++i) {
    display.ty=i;
    display.advanceDisplayRow();
    assert(display.ty==i+8);
    for(bool header : {true,false}) {
      display.drawMenuCursor(i,header);
      assert(display.box==(header?3:8*i+11));
    }
  }
  for(bool result : {true,false}) {
    ok=result;
    steps=0;
    assert(openNamedFileForRead()==result);
    enterDumpFolder();
    assert(steps==123);
  }
  for(int i=0;i<65536;++i) {
    events=0;
    printSmallNumber(i);
    assert(number==unsigned(i) && events==1);
    printSmallNumberLine(i);
    assert(number==unsigned(i) && events==4);
    char expected[100];
    int id=i-32768;
    int len=snprintf(expected,sizeof(expected),"BANKRAM%d.sav",id);
    assert(formatNumberedName("BANKRAM%d.sav",id)==len && !strcmp(fileName,expected));
    memset(romName,'Z',21);
    romName[i%22]=0;
    len=snprintf(expected,sizeof(expected),"GBA/ROM/%s/%d",romName,id);
    assert(formatRomFolder("GBA/ROM/%s/%d",id)==len && !strcmp(expected,folder));
  }
  for(uint32_t x : {0u,1u,1023u,1024u,131071u,131072u,1048575u,1048576u,
                    0x1fffffffu,0x20000000u,0x7fffffffu,0xffffffffu}) {
    events=0;
    printKibibytes(x);
    assert(events==1 && number==(x>>10));
    printMebibytes(x);
    assert(events==2 && number==(x>>20));
    printRomMegabits(x);
    assert(events==3 && number==((x&0x1fffffffu)>>17));
  }
  for(size_t cap=0;cap<=132;cap++) {
    char expected[132]="ROM/TEST", got[132]="ROM/TEST";
    int n=formatText_P(expected,cap,"%s/%s",expected,"C.gba");
    assert(formatTextPair(got,cap,"%s/%s",got,"C.gba")==n && !memcmp(got,expected,132));
    n=formatText_P(expected,cap,",%s,%s,","AAA","BBB");
    assert(formatTextPair(got,cap,",%s,%s,","AAA","BBB")==n && !memcmp(got,expected,132));
  }
  puts("R26 cursor, paths, open/error order, integer range and unit boundaries OK");
}
