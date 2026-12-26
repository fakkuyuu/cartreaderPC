"""Round 7: compare actual GB bank programming and GBA 369-in-1 write/erase traversal."""
import pathlib, subprocess, sys, tempfile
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
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;using word=uint16_t;
bool audioWE;
word romBanks;
unsigned long fileSize;
uint64_t hash,events;
unsigned reads;
void evt(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0,uint64_t d=0){
 if(++events>10000000)std::abort();
 for(uint64_t v:{uint64_t(t),a,b,c,d}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=reads=0;}
void result(){printf("%llu %016llx %u\n",(unsigned long long)events,(unsigned long long)hash,unsigned(romBanks));}
#define F(s) s
void println_Msg(const char* s){evt(1);while(*s)evt(2,byte(*s++));}
void display_Update(){evt(3);}
void blinkLED(){evt(4);}
void startProgressBar(uint32_t n){evt(5,n);}
void draw_progressbar(uint32_t n,uint32_t total){evt(6,n,total);}
void writeGBRegister6000(byte v){evt(7,v);}
void writeGBRegister4000(byte v){evt(8,v);}
void writeGBRegister2000(byte v){evt(9,v);}
void writeByte_GB(word a,byte v){evt(10,a,v);}
void writeReproRangeR4_GB(word& a,word end,byte cmd,uint32_t& p,uint32_t total){
 evt(11,a,end,cmd,p);
 p+=word(end-a);a=end;evt(12,p,total);
}
void mapBlock369in1(uint32_t a){evt(13,a);}
void eraseIntelBlock_GBA(unsigned long a){evt(14,a);}
struct File{void read(byte* data,unsigned n){evt(15,n,reads);for(unsigned i=0;i<n;i++)data[i]=byte(i*13+reads);++reads;}}myFile;
void programIntelBufferR4_GBA(unsigned long a,const byte* data,word n,bool unlock){evt(16,a,n,unlock);evt(17,data[0],data[n-1]);}
'''
main=r'''
int main(){
 for(byte m:{byte(0),byte(1),byte(3),byte(5),byte(7)})
  for(word b:{word(0),word(1),word(2),word(32),word(64),word(128),word(256)})
   for(bool audio:{false,true}){reset();romBanks=b;audioWE=audio;programReproBanksR7_GB(m,2);result();}
 romBanks=0;
 for(byte b:{byte(0),byte(1),byte(7),byte(8),byte(63)})
  for(unsigned long n:{0UL,1UL,0x40000UL,0x40001UL,0x400000UL,0x400001UL,0x2000000UL}){
   fileSize=n;reset();erase369in1(b);result();
   fileSize=n;reset();write369in1(b);result();
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,a=(read(ref,f) for f in ('GB.ino','GBA.ino'))
        gb=fn(g,'static word selectReproMbc1BankR4_GB(word bank) {')+'\n'
        if label=='base':
            gb+='void programReproBanksR7_GB(byte MBC,byte commandSet){'+span(g,'    if (MBC == 1) {\n      if (audioWE)','    // Verify flashrom\n    showVerifyingAndUpdate();')+'}\n'
        else:
            gb+=fn(g,'static void programReproBanksR7_GB(byte MBC, byte commandSet) {')+'\n'
        gba=span(a,'// Erase 369-in-1 repro\nvoid erase369in1(byte blockNumber) {' if label=='base' else '// Shared write/erase traversal.','//******************************************\n// Flash Repro function')
        cpp=d/(label+'.cpp');exe=d/label
        cpp.write_text(common+gb+gba+main)
        subprocess.run(['g++','-include','Cart_Reader/CompactState.h','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    x,y=results
    assert len(x)==len(y)==140,(len(x),len(y))
    diffs=[(i,a,b) for i,(a,b) in enumerate(zip(x,y),1) if a!=b]
    for row in diffs[:12]:print('FAIL',*row)
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(x)} GB and GBA 369-in-1 traversal comparisons.')
