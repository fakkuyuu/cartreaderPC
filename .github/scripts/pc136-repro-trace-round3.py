"""Compare actual round-3 GB Smart, NES and MD flash I/O sequences."""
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

def block(s, start):
    a=s.index(start)
    i=s.index('{',a)
    depth=1
    j=i+1
    while depth:
        if s[j]=='{': depth+=1
        if s[j]=='}': depth-=1
        j+=1
    return s[a:j]

common=r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <algorithm>
using byte=uint8_t;
using word=uint16_t;
byte sdBuffer[512];
uint64_t hash, events;
uint32_t reads, blocks, badAt, remaining, lastAddress;
byte lastData, mode;
bool openOK;
uint16_t gbSmartBanks=3;
byte gbSmartBanksPerFlashChip=3, gbSmartBanksPerFlashBlock=1;
byte gbSmartRomSizeGB=7, gbSmartSramSizeGB=4, gbSmartFlashSizeGB=6;
unsigned long blank, fileSize, toVerify;
byte currChip;
void event(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0) {
    if(++events>3000000) std::abort();
    for(uint64_t v : {uint64_t(t),a,b,c}) { hash^=v; hash*=0x100000001b3ULL; }
}
void reset(byte m=0,uint32_t bad=0xffffffffUL,uint32_t count=0,bool ok=true) {
    hash=0xcbf29ce484222325ULL; events=reads=blocks=lastAddress=blank=0;
    mode=m; badAt=bad; remaining=count; lastData=0; openOK=ok;
}
void result(uint64_t v=0) { printf("%llu %016llx %llu\n",(unsigned long long)events,(unsigned long long)hash,(unsigned long long)v); }
namespace SharedFlashText { const int textCanTOpenFileOnSD=1, textWriteError=2; }
#define FS(x) (x)
void print_Error(int v) { event(1,v); }
void println_Msg(int v) { event(2,v); }
void println_Msg(const char* s) { event(3,(unsigned char)s[0]); }
void formatFixedHex(char* s,unsigned int v,int n) { event(4,v,n); s[0]='a'; s[1]=0; }
void dataIn() { event(5); }
void dataOut() { event(6); }
void dataIn_MD() { event(7); }
void blinkLED() { event(8); }
void gbSmartRemapStartBank(byte a,byte b,byte c) { event(9,a,b,c); }
void writeByte_GB(int a,byte b) { event(10,a,b); }
void gbSmartWriteFlashByte(uint32_t a,byte b) { event(11,a,b); }
byte readByte_GBS(word a) {
    byte v=mode==1 ? (reads==badAt?0xfe:0xff) : mode==2 ? (reads%3==2?0x80:0) : byte(a*13+reads);
    ++reads; event(12,a,v); return v;
}
bool openSelectedFileForRead() { event(13,openOK); return openOK; }
void closeCurrentFile() { event(14); remaining=0; }
void readSdBufferBlock() { event(15,blocks); for(unsigned i=0;i<512;i++) sdBuffer[i]=byte(i*17+blocks); ++blocks; }
void delayMicroseconds(unsigned n) { event(16,n); }
struct File { int read(byte* b,unsigned n) {
    const unsigned got=std::min(n,remaining);
    event(17,n,got);
    for(unsigned i=0;i<got;i++) b[i]=byte(i*7+blocks);
    ++blocks; remaining-=got; return got;
} } myFile;
void A29040B_PRG_Write(uint16_t a,uint8_t b) { event(18,a,b); lastAddress=a;lastData=b; }
void A29040B_CHR_Write(uint16_t a,uint8_t b) { event(19,a,b); lastAddress=a;lastData=b; }
// AVR unsigned int is 16-bit; the host's unsigned int is 32-bit.
// Model truncation at the actual cartridge read interface, including wraparound.
byte read_prg_byte(uint16_t a) { byte v=lastData^(reads++==badAt?1:0); event(20,a,v); return v; }
byte read_chr_byte(uint16_t a) { byte v=lastData^(reads++==badAt?1:0); event(21,a,v); return v; }
word readFlash_MD(unsigned long a) { word v=(sdBuffer[(a%256)*2]<<8)|sdBuffer[(a%256)*2+1]; if(reads++%19==0)v^=1; event(22,a,v); return v; }
word readFlashCFI_MD(byte chip,unsigned long a) { return readFlash_MD(a|(chip==1?(1UL<<20):0)); }
'''

main=r'''
int main() {
  for(uint16_t count : {uint16_t(0),uint16_t(1),uint16_t(3),uint16_t(4)}) {
    gbSmartBanks=count; gbSmartBanksPerFlashChip=count;
    reset(); result(gbSmartVerifyFlash());
    reset(0,0,0,false); result(gbSmartVerifyFlash());
    for(uint32_t bad : {0UL,16384UL,32769UL,0xffffffffUL}) {
      reset(1,bad); result(gbSmartBlankCheckingFlash(0));
    }
    for(byte start : {byte(0),byte(128)}) {
      reset(2); gbSmartEraseFlash(start); result();
    }
  }
  for(uint32_t size : {0UL,1UL,511UL,512UL,513UL,2048UL}) {
    for(uint32_t count : {0UL,17UL,513UL,2048UL}) {
      for(uint32_t bad : {0UL,511UL,0xffffffffUL}) {
        reset(0,bad,count); nesPrg(size,0xff00); result();
        reset(0,bad,count); nesChr(size,0x1f00); result();
      }
    }
  }
  for(unsigned long n : {0UL,1UL,2UL,511UL,512UL,513UL,8192UL,8194UL,16384UL}) {
    reset(); mdOrdinary(n); result(blank);
    for(byte chip : {byte(0),byte(1),byte(2)}) {
      reset(); mdCfi(n,chip); result(blank);
    }
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d)
    outputs=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,n,m=(read(ref,f) for f in ('GBS.ino','NES.ino','MD.ino'))
        gstart='uint32_t gbSmartVerifyFlash() {' if label=='base' else '// Share the two bank-window verification loops;'
        gb=span(g,gstart,'void gbSmartWriteFlashByte(uint32_t myAddress, uint8_t myData) {')
        if label=='base':
            prg=block(n,'while (bytesProcessed < prgSize) {')
            chr=block(n,'while (bytesProcessed < chrSize) {')
            nes=('void nesPrg(uint32_t prgSize,uint32_t prgAddress) { uint32_t bytesProcessed=0; char data_str[10];\n'+prg+'\n}\n'
                +'void nesChr(uint32_t chrSize,uint32_t chrAddress) { uint32_t bytesProcessed=0; char data_str[10];\n'+chr+'\n}\n')
            md0=span(m,'    word d = 0;\n    for (unsigned long currByte = 0; currByte < fileSize / 2; currByte += 256) {','\n    if (blank == 0) {')
            md1=span(m,'  word d = 0;\n  dataIn_MD();\n  for (unsigned long a = 0; a < toVerify / 2; a += 256) {','\n  if (blank == 0) {')
            md='void mdOrdinary(unsigned long n) { fileSize=n; blank=0;\n'+md0+'\n}\nvoid mdCfi(unsigned long n,byte chip) { toVerify=n; currChip=chip; blank=0;\n'+md1+'\n}\n'
        else:
            nes=span(n,'// Keep the PRG and CHR low-level operations separate;','void A29040B_writeFLASH() {')
            nes+='''
void nesPrg(uint32_t size,uint32_t address) { char s[10]; programA29040DataR3_NES(size,address,A29040B_PRG_Write,readA29040PrgR3_NES,s); }
void nesChr(uint32_t size,uint32_t address) { char s[10]; programA29040DataR3_NES(size,address,A29040B_CHR_Write,readA29040ChrR3_NES,s); }
'''
            md=span(m,'// Both ordinary and CFI verification compare identical big-endian SD words.','void verifyFlash_MD() {')
            md+='''
void mdOrdinary(unsigned long n) { blank=0; verifyFlashWordsR3_MD(n,0,true); }
void mdCfi(unsigned long n,byte chip) { blank=0; dataIn_MD(); verifyFlashWordsR3_MD(n,chip,false); }
'''
        cpp=d/(label+'.cpp')
        exe=d/label
        cpp.write_text(common+gb+nes+md+main)
        subprocess.run(['g++','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        outputs.append(subprocess.check_output([str(exe)],text=True,timeout=60))
    base_lines, head_lines = (s.splitlines() for s in outputs)
    assert len(base_lines) == len(head_lines) == 212, (
        f'Unexpected trace counts: {len(base_lines)} / {len(head_lines)}; expected 212')
    mismatches = [(i, a, b) for i, (a, b) in enumerate(zip(base_lines, head_lines), 1) if a != b]
    for i, a, b in mismatches[:12]:
        group = 'GB Smart' if i <= 32 else 'NES' if i <= 176 else 'MD'
        print(f'FAIL: {group} case {i}: base={a}, candidate={b}', flush=True)
    assert not mismatches, f'Round 3 operation trace mismatch: {len(mismatches)} cases'
    print(f'PASS: {len(base_lines)} GB Smart / NES / MD operation trace comparisons.')
