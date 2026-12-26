"""Compare GB Memory ROM/mapping writes and both MD write modes, including error paths."""
import pathlib,subprocess,sys,tempfile
BASE,HEAD=sys.argv[1:]
def read(ref,f):return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{f}'],text=True)
def span(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i+len(a))]
def fn(s,marker):
    i=s.index(marker)+len(marker)-1
    assert s[i]=='{'
    d=1;j=i+1
    while d:
        if s[j]=='{':d+=1
        if s[j]=='}':d-=1
        j+=1
    return s[s.index(marker):j]
common=r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;using word=uint16_t;using boolean=bool;
byte sdBuffer[512];unsigned long fileSize,diskSize,flashSize;
uint64_t hash,events;
unsigned block,polls;
word lastWord,prevWord;
bool openOK,fatal;
#define FS(x) 1
constexpr int open_file_STR=2;
constexpr int file_too_big_STR=3;
void evt(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0){
 if(++events>20000000)std::abort();
 for(uint64_t v:{uint64_t(t),a,b,c}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=block=polls=0;fileSize=123;lastWord=prevWord=0;}
void result(){printf("%llu %016llx %lu\n",(unsigned long long)events,(unsigned long long)hash,fileSize);}
void print_Msg(int x){evt(1,x);}
void display_Update(){evt(2);}
bool openSelectedFileForRead(){evt(3,openOK);return openOK;}
struct File{unsigned long fileSize(){evt(4,diskSize);return diskSize;}}myFile;
void print_FatalError(int x){evt(5,x);if(fatal)throw x;}
void print_Error(int x){evt(6,x);}
void closeCurrentFile(){evt(7);}
void printDoneLine(){evt(8);}
void blinkLED(){evt(9);}
void send_GBM(byte cmd){evt(10,cmd);}
void writeByte_GBM(word a,byte v){evt(11,a,v);}
byte readByte_GBM(word a){byte v=(polls++%3==2)?0x80:0;evt(12,a,v);return v;}
void readSdBuffer128(){evt(13,block);for(unsigned i=0;i<128;i++)sdBuffer[i]=byte(i*17+block*131);++block;}
void readSdBufferBlock(){evt(14,block);for(unsigned i=0;i<512;i++)sdBuffer[i]=byte(i*17+block*131);++block;}
void writeFlash_MD(unsigned long a,word v){evt(15,a,v);prevWord=lastWord;lastWord=v;polls=0;}
word readFlash_MD(unsigned long a){word v=prevWord^(polls++==0?0x80:0);evt(16,a,v);return v;}
void dataIn_MD(){evt(17);}
void dataOut_MD(){evt(18);}
void showOpenFileErrorAndUpdate(){evt(19);}
void delayMicroseconds(unsigned n){evt(20,n);}
void busyCheck_MD(){evt(21);}
void startProgressBar(uint32_t n){evt(22,n);}
void draw_progressbar(uint32_t n,uint32_t total){evt(23,n,total);}
void appendSelectedFilePath(){evt(24);}
void showFlashingFileAndUpdate(){evt(25);}
'''
main=r'''
int main(){
 for(bool open:{false,true})for(bool mapping:{false,true})
  for(unsigned long n:{0UL,1UL,127UL,128UL,129UL,0x4000UL,0x8000UL,0x10000UL,0x104000UL}){
   reset();openOK=open;fatal=true;diskSize=n;
   try{if(mapping)writeMapping_GBM();else writeFlash_GBM();}catch(int){}
   result();
  }
 for(bool open:{false,true})for(bool buffered:{false,true})
  for(bool stop:{false,true})
   for(unsigned long n:{0UL,1UL,2UL,127UL,128UL,129UL,511UL,512UL,513UL,4096UL,8192UL,8193UL,16384UL}){
    reset();openOK=open;fatal=stop;diskSize=n;flashSize=8192;
    try{if(buffered)write29GL_MD();else write29F1610_MD();}catch(int){}
    result();
   }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);out=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,m=(read(ref,f) for f in ('GBM.ino','MD.ino'))
        gb=span(g,'// Flash write setup shared by ROM and mapping writers;','static void enterGbmHiddenMappingP51()')
        gb+=fn(g,'void writeMapping_GBM() {')+'\n'
        md=span(m,'static void sendReproCommand_MD(byte command) __attribute__','void resetFlash_MD() {')
        md+=span(m,'static bool openReproWrite_MD() __attribute__','void idFlash_MD() {')
        cpp=d/(label+'.cpp');exe=d/label
        cpp.write_text(common+gb+md+main)
        subprocess.run(['g++','-include','Cart_Reader/CompactState.h','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        out.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    a,b=out
    assert len(a)==len(b)==140,(len(a),len(b))
    diffs=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for row in diffs[:12]:print('FAIL',*row)
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(a)} GB Memory and MD write comparisons.')
