"""Compare round-2 actual page loops and erase sequences on the host."""
import pathlib
import re
import subprocess
import sys
import tempfile

BASE, HEAD = sys.argv[1:]
def read(ref, file):
    return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{file}'], text=True)

def span(s, start, end):
    a=s.index(start)
    return s[a:s.index(end,a+len(start))]

common=r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;
using word=uint16_t;
byte sdBuffer[512], audioWE, PORTH;
unsigned long fileSize;
uint64_t hash, events;
unsigned reads;
void event(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0) {
  for(uint64_t v : {uint64_t(t),a,b,c}) { hash ^= v; hash *= 0x100000001b3ULL; }
  ++events;
}
void readSdBufferBlock() { event(1); for(unsigned i=0;i<512;++i) sdBuffer[i]=byte(i*17+(i>>2)); }
void sendFlashCommand_GB(byte cmd, byte cs) { event(2,cmd,cs,PORTH); }
void writeByte_GB(int addr,byte value,byte audio) { event(3,addr,value,audio); }
void busyCheck_GB(unsigned long addr,byte data) { if(PORTH&64) std::abort(); event(4,addr,data,PORTH); }
void writeBank_SFM(word bank,unsigned long addr,byte value) { event(5,bank,addr,value); }
void eraseIntelBlock_GBA(unsigned long addr) { event(6,addr); }
void blinkLED() { event(7); }
void setAddress_N64(unsigned long addr) { event(8,addr); }
void writeWord_N64(word data) { event(9,data); reads=0; }
word readWord_N64() { word v=(reads++ % 3==2)?0xffff:0; event(10,v); return v; }
void reset() { hash=0xcbf29ce484222325ULL; events=reads=0; PORTH=0xff; for(unsigned i=0;i<512;++i) sdBuffer[i]=byte(i*19+3); }
void result() { printf("%llu %016llx\n",(unsigned long long)events,(unsigned long long)hash); }
'''
main=r'''
int main() {
  for(byte cs : {byte(0),byte(1),byte(2)}) {
    for(byte audio : {byte(0),byte(1)}) {
      for(word addr : {word(0),word(0x4000),word(0x7e00)}) {
        audioWE=audio;
        reset(); gb0(addr,cs); result();
        reset(); gb1(addr,cs); result();
        reset(); gb2(addr,cs); result();
        reset(); gb3(addr,cs); result();
      }
    }
  }
  for(word bank : {word(0),word(1),word(0xc0),word(0xe0)}) {
    for(unsigned long addr : {0UL,0x8000UL,0xff80UL}) {
      reset(); sfm0(bank,addr); result();
      reset(); sfm1(bank,addr); result();
    }
  }
  for(unsigned long size : {0UL,1UL,0x1ffffUL,0x20000UL,0x20001UL,0xffffffUL,0x1000000UL,0x1ffffffUL,0x2000000UL}) {
    fileSize=size;
    reset(); eraseIntel4000_GBA(); result();
    reset(); eraseIntel4400_GBA(); result();
  }
  for(unsigned long addr : {0UL,0x10000000UL,0x12000000UL}) {
    reset(); eraseIntel4400Block_N64(addr); result();
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d)
    results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        gb=read(ref,'GB.ino')
        sfm=read(ref,'SFM.ino')
        gba=read(ref,'GBA.ino')
        n64=read(ref,'N64.ino')
        if label=='base':
            gb_body=span(gb,'void writeFlash_GB(byte MBC, byte commandSet, boolean flashErase) {','void sendCFICommand_GB(byte cmd)')
            pages=list(re.finditer(r'^([ \t]*)readSdBufferBlock\(\);\n\n\1for \(int currByte = 0; currByte < 512; currByte\+\+\) \{\n.*?^\1\}',gb_body,re.M|re.S))
            assert len(pages)==4
            gb_code='\n'.join(f'void gb{i}(word currAddr, byte commandSet) {{\n{m.group(0)}\n}}' for i,m in enumerate(pages))
            sfm_body=span(sfm,'void writeFlash_SFM(int startBank, uint32_t pos) {','// Delay between write operations based on status register')
            pages=list(re.finditer(r'^([ \t]*)for \(byte c = 0; c < 128; c\+\+\) \{\n.*?^\1\}',sfm_body,re.M|re.S))
            assert len(pages)==2
            sfm_code='\n'.join(f'void sfm{i}(word currBank, unsigned long currByte) {{\n{m.group(0)}\n}}' for i,m in enumerate(pages))
            gba_start='void eraseIntel4000_GBA() {'
            n64_start='static void eraseIntel4400Block_N64(unsigned long blockAddress) __attribute__'
        else:
            gb_code=span(gb,'static void writeReproPage_GB(word currAddr, byte commandSet) __attribute__','void writeFlash_GB(byte MBC, byte commandSet, boolean flashErase) {')
            gb_code+='\n'.join(f'void gb{i}(word a,byte c) {{writeReproPage_GB(a,c);}}' for i in range(4))
            sfm_code=span(sfm,'static void writeReproPage_SFM(word bank, unsigned long address) __attribute__','void writeFlash_SFM(int startBank, uint32_t pos) {')
            sfm_code+='\n'.join(f'void sfm{i}(word b,unsigned long a) {{writeReproPage_SFM(b,a);}}' for i in range(2))
            gba_start='static void eraseIntelPrefix_GBA(unsigned long lastBlock) __attribute__'
            n64_start='static void waitReproReady_N64(unsigned long address) __attribute__'
        code=common+gb_code+sfm_code+span(gba,gba_start,'static void sectorEraseAMD_GBA')+span(n64,n64_start,'void eraseIntel4400_N64() {')+main
        cpp=d/(label+'.cpp')
        exe=d/label
        cpp.write_text(code)
        subprocess.run(['g++','-include','Cart_Reader/CompactState.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=60))
    assert results[0]==results[1], 'Round 2 operation trace mismatch'
    print(f'PASS: {len(results[0].splitlines())} GB/SFM page and GBA/N64 erase trace comparisons.')
