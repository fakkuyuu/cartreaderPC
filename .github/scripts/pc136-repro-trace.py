"""Compare host-simulated write/address/poll traces of the actual repro functions."""
import pathlib
import subprocess
import sys
import tempfile

BASE, HEAD = sys.argv[1:]
def source(ref, file, start, end):
    s = subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{file}'], text=True)
    a = s.index(start)
    return s[a:s.index(end,a+len(start))]

common = r'''
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
using byte=uint8_t;
using word=uint16_t;
unsigned long fileSize, romBase=0x10000000UL;
char cartID[5]="2201";
byte sdBuffer[512];
uint64_t hash=0xcbf29ce484222325ULL, events=0;
unsigned block=0, reads=0;
word lastData=0, lastWord=0, prevWord=0;
void evt(unsigned kind, uint64_t a=0, uint64_t b=0) {
  if (++events > 4000000) std::abort();
  for (uint64_t v : {uint64_t(kind),a,b}) {
    hash ^= v; hash *= 0x100000001b3ULL;
  }
}
void readSdBufferBlock() { evt(1,block); for(int i=0;i<512;++i) sdBuffer[i]=byte(i*17+block*131+(i>>3)); ++block; }
void blinkLED() { evt(2); }
void startProgressBar(uint32_t n) { evt(3,n); }
void draw_progressbar(uint32_t n,uint32_t total) { evt(4,n,total); }
void writeWord_GBA(unsigned long a, word w) { evt(5,a,w); lastData=w; }
word readWord_GBA(unsigned long a) { evt(11,a,0x80); return 0x80; }
void writeWord_GAB(unsigned long a, word w) { evt(6,a,w); reads=0; }
word readWord_GAB(unsigned long a) { word w=lastData ^ (reads++==0 ? 0x80:0); evt(7,a,w); return w; }
void setAddress_N64(unsigned long a) { evt(8,a); }
void writeWord_N64(word w) { evt(9,w); prevWord=lastWord; lastWord=w; reads=0; }
word readWord_N64() { word w=prevWord ^ (reads++==0 ? 0x8080:0); evt(10,w); return w; }
void resetTrace(unsigned long size) { fileSize=size; hash=0xcbf29ce484222325ULL; events=block=reads=0; lastData=lastWord=prevWord=0; }
void result() { printf("%llu %016llx\n",(unsigned long long)events,(unsigned long long)hash); }
'''
common = '#include <initializer_list>\n'+common
main = r'''
int main() {
  for (unsigned long n : {0UL,1UL,65536UL,65537UL,131073UL}) {
    resetTrace(n); writeMSP55LV128_GBA(); result();
    resetTrace(n); writeMX29GL128E_GBA(); result();
  }
  for (unsigned long n : {0UL,1UL,512UL,513UL,2049UL}) {
    resetTrace(n); writeMSP55LV100_N64(1024); result();
    for (byte buf : {byte(32),byte(64),byte(128)}) {
      resetTrace(n); writeFlashBuffer_N64(1024,buf); result();
    }
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d)
    results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        gba_start='void writeMSP55LV128_GBA() {' if label=='base' else '// Share the AMD write-buffer sequence without changing chip commands.'
        n64_start='void writeMSP55LV100_N64(unsigned long sectorSize) {' if label=='base' else '// Share buffered AMD writes; retain dual-x8 command words and polling.'
        gba_code=source(ref,'GBA.ino',gba_start,'boolean verifyFlashrom_GBA() {')
        if label=='candidate' and 'writeReproBufferR8_GBA' in gba_code:
            gba_code=source(ref,'GBA.ino','static void programIntelBufferR4_GBA(unsigned long address, const byte* data, word count, bool unlock) __attribute__',gba_start)+gba_code
        code=common+gba_code+source(ref,'N64.ino',n64_start,'// Write MX29LV640 flashrom without write buffer')+main
        cpp=d/(label+'.cpp')
        exe=d/label
        cpp.write_text(code)
        subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=60))
    assert results[0]==results[1], 'Repro bus-operation trace mismatch'
    print(f'PASS: {len(results[0].splitlines())} GBA/N64 trace comparisons including forced busy polls.')
