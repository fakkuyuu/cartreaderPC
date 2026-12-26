"""Differential checks for R16. Compile the actual tables and output helpers."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
src = root / "Cart_Reader"
def baseline(name):
    return subprocess.check_output(["git", "show", sys.argv[1]+":Cart_Reader/"+name],
                                   cwd=root, text=True)
def fn(s, marker):
    start = s.index(marker)
    return s[start:s.index("\n}", start)+2]

old = baseline("NES.ino")
now = (src/"NES.ino").read_text()
oldled = fn(baseline("Cart_Reader.ino"), "void rgbLed(byte Color) {")
led = fn((src/"Cart_Reader.ino").read_text(), "void rgbLed(byte Color) {")
# R29 routes the same Flash strings through the shared console functions.
# Expand only verified one-statement wrappers before the exact comparison.
report = led[led.index("#ifdef PC_MENU"):]
storage = (src/"PcStorage.cpp").read_text()
for helper, method in [("pcPrintFlash", "print"), ("pcPrintlnFlash", "println")]:
    signature = "void "+helper+"(const __FlashStringHelper* text) {"
    assert fn(storage, signature) == signature+"\n  PcConsole."+method+"(text);\n}"
    report = report.replace(helper+"(", "PcConsole."+method+"(")
assert report == oldled[oldled.index("#ifdef PC_MENU"):]
assert led.split("#else\n")[1].split("#endif")[0] == oldled.split("{\n",1)[1].split("#ifdef PC_MENU")[0]
assert 'if (!sd.exists(fileName) && openNamedOutputFile())' in fn(now, "void CreateRAMFileInSD() {")
assert 'myFile = sd.open' not in now
rows = re.compile(r"^\s*nesMapperRow\(([\d, ]+)\)", re.M)
assert rows.findall(old) == rows.findall(now)
assert len(set(row.split(",")[0] for row in rows.findall(now))) == 196
main = r"""
#include <avr/pgmspace.h>
#include <cassert>
#include <cstdint>
#include <string>
#include <vector>
#include "CompactText.h"
#define PROGMEM
#define pgm_read_word(p) (*(p))
#define F(x) (x)
#define _BV(n) (1U << (n))
#define COM1B1 5
#define COM1A1 7
#define COM2A1 7
using byte = uint8_t;
byte SREG, DDRB, PORTB, TCCR1A, TCCR2A;
void cli() { SREG &= 0x7f; }
void setColor_RGB(byte r, byte g, byte b) {
  DDRB |= 0x70;
  PORTB = (PORTB & ~0x70) | (r ? 0 : 64) | (g ? 0 : 32) | (b ? 0 : 16);
  TCCR1A &= ~0xa0;
  TCCR2A &= ~0x80;
}
"""
main += oldled.replace("void rgbLed(", "void referenceLed(") + "\n"
main += "#define HW3\n#define __AVR_ATmega2560__\n#define ENABLE_CA_LED\n" + led + "\n"
# AVR aligns uint16_t to a single byte. Match that ABI for the mapper rows.
main += "#pragma pack(push, 1)\n"
main += now[now.index("struct mapper_NES {"):now.index("\n};\n",now.index("mapsize[] PROGMEM"))+4]
main += "#pragma pack(pop)\n"
main += now[now.index("static_assert(sizeof(mapsize)"):now.index("uint16_t mapselect;")]
main += "\nuint16_t mapper;\n"
for data, ns in [(old,"before"),(now,"after")]:
    main += "\nnamespace "+ns+" {\nuint8_t prglo, prghi, chrlo, chrhi, ramlo, ramhi;\n"
    main += fn(data, "void checkMapperSize() {") + """
std::vector<int> bounds() {
  prglo=prghi=chrlo=chrhi=ramlo=ramhi=255;
  checkMapperSize();
  return {prglo,prghi,chrlo,chrhi,ramlo,ramhi};
}
"""
    for label in ["PRG","CHR"]:
        marker="void read"+label+"(bool readrom) {"
        block = fn(data, marker)
        if label == "PRG" and ns == "after":
            # Reassemble the split switch and wrapper for a full source comparison.
            # Match both R16 and the R17 per-function compiler attribute.
            helper = fn(now, "dispatchPrg_NES(uint8_t index, int prgBanks16K) {")
            locals_, cases = helper.split("  if (index != mapcount) {\n")
            locals_ = locals_[locals_.index("  word base = 0x8000;"):]
            cases = cases.removesuffix("  }\n}").replace("switch (index)", "switch (mapperIndex_NES(mapper))")
            block = block.replace("  if (myFile) {", locals_+"  if (myFile) {", 1)
            block = block.replace("prgBanks16K, 0x8000", "prgBanks16K, base")
            block = block.replace("      dispatchPrg_NES(mapperIndex_NES(mapper), prgBanks16K);\n", cases)
        # Normalization ensures every bank write, loop and case body survives.
        normalized = re.sub(r"case nesCase\((\d+)\):",r"case \1:",block)
        normalized = normalized.replace("switch (mapperIndex_NES(mapper))","switch (mapper)")
        normalized = normalized.replace('createChipFile_NES("'+label+'");','Create'+label+'FileInSD();')
        assert normalized == fn(old, marker)
        labels = re.findall(r"^\s+case ([^:]+):", block, re.M)
        assert len(labels) == {"PRG":195,"CHR":142}[label]
        # Include the normally packed cases here as well to check both builds.
        main += "int "+label+"() { "+re.search(r"switch \(.+?\) \{",block).group()+"\n"
        main += "".join("case "+v+": return "+str(i)+";\n" for i,v in enumerate(labels))
        main += "default: return -1; } }\n"
    main += "}\n"
main += r"""
enum {O_RDWR=2,O_CREAT=4,red_color=1,black_color=7};
std::vector<std::string> tried;
std::string opened, message;
int taken;
bool fatal;
struct {
  bool exists(const char* path) { tried.emplace_back(path); return int(tried.size()) <= taken; }
} sd;
struct {
  bool open(const char* path,int flags) {
    assert(flags==(O_RDWR|O_CREAT) && opened.empty());
    opened = path;
    return true;
  }
} myFile;
void display_Clear() {}
void display_Update() {}
void print_Msg(const char* p) { message += p; }
void println_Msg(const char* p) { message += p; }
void fatalSdError() { fatal=true; }
"""
main += fn(now, "static void __attribute__((noinline)) createChipFile_NES(")
main += r"""
int main() {
  for (unsigned n=0; n<65536; ++n) {
    mapper=n;
    assert(before::bounds()==after::bounds());
    assert(before::PRG()==after::PRG());
    assert(before::CHR()==after::CHR());
  }
  for (unsigned color=0;color<256;++color)
    for (unsigned bits=0;bits<256;++bits) {
      SREG=DDRB=PORTB=TCCR1A=TCCR2A=bits;
      referenceLed(color);
      const byte d=DDRB,p=PORTB,a=TCCR1A,b=TCCR2A;
      SREG=DDRB=PORTB=TCCR1A=TCCR2A=bits;
      rgbLed(color);
      assert(d==DDRB && p==PORTB && a==TCCR1A && b==TCCR2A && SREG==bits);
    }
  for (const char* prefix: {"PRG","CHR"})
    for (taken=0;taken<=100;++taken) {
      tried.clear(); opened.clear(); message.clear(); fatal=false;
      createChipFile_NES(prefix);
      assert(tried.size()==unsigned(taken==100 ? 100 : taken+1));
      for (unsigned i=0;i<tried.size();++i) {
        char name[32];
        if (i) snprintf(name,sizeof name,"%s.%02u.bin",prefix,i-1);
        else snprintf(name,sizeof name,"%s.bin",prefix);
        assert(tried[i]==name);
      }
      if (taken==100)
        assert(fatal && opened.empty() && message==std::string(prefix)+".bin: no available name");
      else assert(!fatal && opened==tried.back());
    }
  puts("PASS: 65536 mapper IDs (bounds, PRG, CHR), 65536 LED cases, 202 chip file selections");
}
"""
with tempfile.TemporaryDirectory() as d:
    cpp = Path(d)/"main.cpp"
    cpp.write_text(main)
    exe = Path(d)/"test"
    subprocess.run(["g++","-std=gnu++11","-Os","-I"+str(root/".github/scripts/pc136-host"),
                    "-I"+str(src),str(cpp),str(src/"CompactText.cpp"),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True,timeout=30)
