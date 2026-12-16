"""Round 12: compare complete N64 erase traversals and MD mode transitions."""
import pathlib
import subprocess
import sys
import tempfile
BASE, HEAD = sys.argv[1:]
def read(ref, f):
    return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{f}'], text=True)
def span(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i+len(a))]
def fn(s, marker):
    i=s.index(marker)
    j=i+len(marker)
    depth=1
    while depth:
        depth+=(s[j]=='{')-(s[j]=='}')
        j+=1
    return s[i:j]
common=r'''
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;
using word=uint16_t;
using boolean=bool;
unsigned long romBase=0x10000000UL,fileSize,lastAddr;
word cartSize,flashid;
char cartID[16],flashid_str[16];
uint64_t hash,events;
unsigned reads, pattern, mdReads;
void evt(unsigned t,uint64_t a=0,uint64_t b=0){
  if(++events>3000000)std::abort();
  for(uint64_t v:{uint64_t(t),a,b}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=reads=mdReads=lastAddr=0;cartSize=32;flashid=0;strcpy(cartID,"");strcpy(flashid_str,"");}
void result(){printf("%llu %016llx %u %04x %s\n",(unsigned long long)events,(unsigned long long)hash,unsigned(cartSize),unsigned(flashid),flashid_str);}
#define F(x) x
void print_Msg(const char* s){for(;*s;s++)evt(1,static_cast<unsigned char>(*s));evt(2);}
void showEraseLabelAndUpdate(){evt(3);}
void display_Update(){evt(4);}
void blinkLED(){evt(5);}
void delay(unsigned long x){evt(6,x);}
void setAddress_N64(unsigned long x){lastAddr=x;evt(7,x);}
void writeWord_N64(word x){evt(8,x);}
word readWord_N64(){word v;unsigned i=reads++%4;if(pattern==0)v=0xffff;else if(pattern==1)v=(i==0?0:i==1?0x80:i==2?0x8000:0xffff);else v=(i<2?0:0xffff);evt(9,lastAddr,v);return v;}
void dataOut_MD(){evt(10);}
void dataIn_MD(){evt(11);}
void writeFlash_MD(unsigned long a,word d){evt(12,a,d);}
word readFlash_MD(unsigned long a){word d=word((pattern<<12)|(mdReads++?0x89:0xc2));evt(13,a,d);return d;}
void formatFlashId(){snprintf(flashid_str,sizeof flashid_str,"%04X",unsigned(flashid));evt(14,flashid);}
'''
main=r'''
int main(){
  for(unsigned pat=0;pat<3;pat++){
    pattern=pat;
    for(unsigned long size:{0UL,1UL,0x7fffUL,0x8000UL,0x1ffffUL,0x20000UL,0x20001UL,0x7fffffUL,0x800000UL,0x800001UL,0x1ffffffUL,0x2000000UL,0x2000001UL,0x4000000UL}){
      for(word initial:{word(0),word(32),word(64)}){
        reset();cartSize=initial;fileSize=size;eraseIntel4400_N64();result();
      }
      reset();fileSize=size;eraseMSP55LV100_N64();result();
      for(unsigned long sector:{0x8000UL,0x20000UL}){
        for(word id:{word(0x227e),word(0x22c9),word(0x22cb),word(0x7e7e),word(0)}){
          for(const char* sub:{"2201","2100","CONF"}){
            reset();fileSize=size;flashid=id;strcpy(cartID,sub);eraseSector_N64(sector);result();
          }
        }
      }
    }
    reset();eraseFlashrom_N64();result();
    reset();resetFlash_MD();result();
    reset();idFlash_MD();result();
    reset();evt(15,readStatusReg_MD());result();
  }
}
'''
with tempfile.TemporaryDirectory() as tmp:
    d=pathlib.Path(tmp)
    results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        n,m=(read(ref,f) for f in ('N64.ino','MD.ino'))
        nc=fn(n,'void sendFlashromCommand_N64(unsigned long addr, byte cmd) {')+'\n'
        nc+=span(n,'static void waitReproReady_N64(unsigned long address) __attribute__','boolean blankcheckFlashrom_N64() {')
        md=span(m,'static void sendReproCommand_MD(byte command) __attribute__','static bool openReproWrite_MD() __attribute__')
        md+=fn(m,'void idFlash_MD() {')+'\n'+fn(m,'byte readStatusReg_MD() {')+'\n'
        cpp=d/(label+'.cpp')
        exe=d/label
        cpp.write_text(common+nc+md+main)
        subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=120).splitlines())
    a,b=results
    assert len(a)==len(b)==1440,(len(a),len(b))
    diff=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for i,x,y in diff[:12]:print(f'FAIL case {i}: {x} != {y}')
    assert not diff,f'{len(diff)} operation trace mismatches'
    print(f'PASS: {len(a)} N64 full-chip erase and MD command-mode comparisons.')
