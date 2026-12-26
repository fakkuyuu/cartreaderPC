"""Compare all N64 repro write modes and MD CFI file traversal, using actual extracted functions."""
import pathlib
import subprocess
import sys
import tempfile

BASE, HEAD = sys.argv[1:]
def read(ref,f):
    return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{f}'],text=True)
def span(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i+len(a))]
def fn(s,marker):
    i=s.index(marker)+len(marker)-1
    assert s[i]=='{'
    depth=1
    j=i+1
    while depth:
        if s[j]=='{':depth+=1
        if s[j]=='}':depth-=1
        j+=1
    return s[s.index(marker):j]

common=r'''
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <initializer_list>
using byte=uint8_t;
using word=uint16_t;
using std::min;
unsigned long fileSize, romBase=0x10000000UL;
char cartID[5]="2201";
byte sdBuffer[512];
uint64_t hash,events;
unsigned block,reads;
word lastWord,prevWord;
byte mode;
bool openOK, fatal;
unsigned long diskSize,totalFlashSizeCFI,flashSizeCFI[4];
const int file_too_big_STR=1;
void evt(unsigned kind,uint64_t a=0,uint64_t b=0,uint64_t c=0){
  if(++events>50000000)std::abort();
  for(uint64_t v:{uint64_t(kind),a,b,c}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(unsigned long n,byte m){fileSize=n;mode=m;hash=0xcbf29ce484222325ULL;events=block=reads=0;lastWord=prevWord=0;}
void result(){printf("%llu %016llx\n",(unsigned long long)events,(unsigned long long)hash);}
void readSdBufferBlock(){evt(1,block);for(unsigned i=0;i<512;i++)sdBuffer[i]=byte(i*17+block*131+(i>>3));++block;}
void blinkLED(){evt(2);}
void startProgressBar(uint32_t n){evt(3,n);}
void draw_progressbar(uint32_t n,uint32_t total){evt(4,n,total);}
void setAddress_N64(unsigned long a){evt(5,a);}
void writeWord_N64(word w){evt(6,w);prevWord=lastWord;lastWord=w;reads=0;}
word readWord_N64(){
  word good=mode==2?0x80:mode==3?lastWord:prevWord;
  word w=good^(reads++==0?0x8080:0);evt(7,w);return w;
}
bool openSelectedFileForRead(){evt(8,openOK);return openOK;}
struct File{unsigned long fileSize(){evt(9,diskSize);return diskSize;}}myFile;
void print_FatalError(int v){evt(10,v);if(fatal)throw v;}
void fatalSdError(){evt(11);}
void showOpenFileErrorAndUpdate(){evt(15);}
void closeCurrentFile(){evt(12);}
void writeCFIChip_MD(byte chip,unsigned long count,unsigned long total){evt(13,chip,count,total);}
void verifyFlashCFIChip_MD(byte chip,unsigned long count){evt(14,chip,count);}
'''
main=r'''
int main(){
  for(unsigned long n:{0UL,1UL,511UL,512UL,513UL,2049UL}){
    reset(n,0);writeFlashBuffer_N64(1024,32);result();
    reset(n,0);writeFlashBuffer_N64(1024,64);result();
    reset(n,0);writeFlashBuffer_N64(1024,128);result();
    reset(n,1);writeMSP55LV100_N64(1024);result();
    reset(n,3);writeFlashrom_N64(1024);result();
  }
  for(unsigned long n:{0UL,1UL,131072UL,131073UL}){reset(n,2);writeIntel4400_N64();result();}
  for(bool open:{false,true}){
    for(unsigned long n:{0UL,1UL,511UL,512UL,513UL,1024UL,1025UL}){
      for(bool writing:{false,true}){
        for(bool stop:{false,true}){
          reset(0,0);openOK=open;diskSize=n;fatal=stop;
          totalFlashSizeCFI=1024;flashSizeCFI[0]=512;flashSizeCFI[1]=512;flashSizeCFI[2]=512;
          try{if(writing)writeCFI_MD();else verifyFlashCFI_MD();}catch(int){}
          result();
        }
      }
    }
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);out=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        n,m=(read(ref,f) for f in ('N64.ino','MD.ino'))
        if label=='base':
            nc=fn(n,'void sendFlashromCommand_N64(unsigned long addr, byte cmd) {')+'\n'
            nc+=fn(n,'static void waitReproReady_N64(unsigned long address) {')+'\n'
            nc+=span(n,'// Write Intel flashrom\nvoid writeIntel4400_N64() {','unsigned long verifyFlashrom_N64() {')
            md=fn(m,'void writeCFI_MD() {')+'\n'+fn(m,'void verifyFlashCFI_MD() {')+'\n'
        else:
            nc=span(n,'// Share buffered AMD writes; retain dual-x8 command words and polling.','unsigned long verifyFlashrom_N64() {')
            md=fn(m,'static void transferCfiFileR6_MD(bool writing) {')+'\n'+fn(m,'void writeCFI_MD() {')+'\n'+fn(m,'void verifyFlashCFI_MD() {')+'\n'
        cpp=d/(label+'.cpp');exe=d/label
        cpp.write_text(common+nc+md+main)
        subprocess.run(['g++','-include','Cart_Reader/CompactState.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        out.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    a,b=out
    assert len(a)==len(b)==90,(len(a),len(b))
    diffs=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for i,x,y in diffs[:12]:print(f'FAIL {i}: {x} != {y}')
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(a)} N64 write mode and MD CFI traversal comparisons.')
