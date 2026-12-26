"""Round 8: GB blank/verify and CFI setup, GBA buffered programming, N64 selection."""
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
#include <cstring>
#include <initializer_list>
using byte=uint8_t;using word=uint16_t;using boolean=bool;
word romBanks; byte romType;
unsigned long fileSize;
byte sdBuffer[512];
char cartID[5];word flashid;
uint64_t hash,events;
unsigned reads,blocks;
word lastData;
#define FS(x) 1
void evt(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0){
 if(++events>5000000)std::abort();
 for(uint64_t v:{uint64_t(t),a,b,c}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=reads=blocks=0;lastData=0;}
void result(){printf("%llu %016llx\n",(unsigned long long)events,(unsigned long long)hash);}
void println_Msg(int x){evt(1,x);}
void display_Update(){evt(2);}
void blinkLED(){evt(3);}
void writeGBRegister2000(byte x){evt(4,x);}
void writeGBRegister4000(byte x){evt(5,x);}
void writeGBRegister6000(byte x){evt(6,x);}
void writeByte_GB(word a,byte v){evt(7,a,v);}
void blankCheckRange_GB(word a,word end){evt(8,a,end);}
void verifyFlashRange_GB(word& a,word end){evt(9,a,end);a=end;}
void delay(unsigned long x){evt(10,x);}
void readSdBufferBlock(){evt(11,blocks);for(unsigned i=0;i<512;i++)sdBuffer[i]=byte(i*17+blocks*131);++blocks;}
void writeWord_GBA(unsigned long a,word v){evt(12,a,v);lastData=v;reads=0;}
void writeWord_GAB(unsigned long a,word v){evt(13,a,v);reads=0;}
word readWord_GBA(unsigned long a){word v=reads++==0?0:0x80;evt(14,a,v);return v;}
word readWord_GAB(unsigned long a){word v=lastData^(reads++==0?0x80:0);evt(15,a,v);return v;}
void writeFlashBuffer_N64(unsigned long n,byte b){evt(16,n,b);}
void writeMSP55LV100_N64(unsigned long n){evt(17,n);}
void writeFlashrom_N64(unsigned long n){evt(18,n);}
void writeIntel4400_N64(){evt(19);}
void resetIntel4400_N64(){evt(20);}
#define F(s) s
void print_FatalError(const char*){evt(21);}
'''
main=r'''
int main(){
 for(word b:{word(0),word(1),word(2),word(32),word(64),word(128),word(256)})
  for(byte type:{byte(0),byte(1),byte(4),byte(5),byte(0xff)}){
   romBanks=b;romType=type;
   for(byte mbc:{byte(0),byte(1),byte(3),byte(5)}){
    reset();blankGB(mbc);result();reset();verifyGB(mbc);result();
   }
   reset();blankCFI();result();reset();verifyCFI();result();
  }
 for(bool m:{false,true}){reset();startCFIMode(m);result();}
 for(unsigned long n:{0UL,1UL,65536UL,65537UL,131072UL,131073UL}){
  fileSize=n;reset();writeIntel4000_GBA();result();
  reset();writeMSP55LV128_GBA();result();reset();writeMX29GL128E_GBA();result();
 }
 for(word id:{word(0),word(0x227e),word(0x7e7e),word(0x22c9),word(0x22cb),word(0x8813),word(0x8816),word(0xffff)})
  for(const char* sub:{"3901","2100","2201","2101","2301","CONF"})
   for(unsigned long sector:{0UL,0x8000UL})for(byte buffer:{byte(0),byte(32),byte(64),byte(128)}){
    flashid=id;strcpy(cartID,sub);reset();selectN64(sector,buffer);result();
   }
 for(unsigned i=0;i<256;i++){reset();evt(22,selectErase(byte(i)));result();}
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,a,n=(read(ref,f) for f in ('GB.ino','GBA.ino','N64.ino'))
        gba=span(a,'static void programIntelBufferR4_GBA(unsigned long address, const byte* data, word count, bool unlock) __attribute__','boolean verifyFlashrom_GBA() {')
        gb=fn(g,'void startCFIMode(boolean x16Mode) {')+'\n'
        if label=='base':
            gb+='void blankGB(byte MBC){'+span(g,'      // Blankcheck\n      println_Msg(FS(SharedFlashText::textBlankcheck));','    }\n\n    programReproBanksR7_GB')+'}\n'
            gb+='void blankCFI(){'+span(g,'    // Blankcheck\n    println_Msg(FS(SharedFlashText::textBlankcheck));','    println_Msg(F("Writing flash MBC3/5"));')+'}\n'
            gb+='void verifyGB(byte MBC){'+span(g,'      word romAddress = 0;\n\n      // Read number of banks and switch banks','    }\n\n    // Close the file:')+'}\n'
            gb+='void verifyCFI(){'+span(g,'    // Verify flashrom\n    word romAddress = 0;','    // Close the file:')+'}\n'
            sel=span(n,'      if ((strcmp(cartID, "3901") == 0) && (flashid == 0x227E)) {','      // Close the file:')
            erase=span(n,'    switch (n64FlashErase) {','\n    display_Clear();')
        else:
            gb+=fn(g,'static void blankReproBanksR8_GB(bool switched) {')+'\n'+fn(g,'static void verifyReproBanksR8_GB(bool switched) {')+'\n'
            gb+='void blankGB(byte MBC){blankReproBanksR8_GB(MBC>0);}\nvoid blankCFI(){blankReproBanksR8_GB(true);}\nvoid verifyGB(byte MBC){verifyReproBanksR8_GB(MBC>0);}\nvoid verifyCFI(){verifyReproBanksR8_GB(true);}\n'
            sel=span(n,'      if (flashid == 0x227E) {\n        byte selectedBuffer = 32;','      // Close the file:')
            erase='selectedErase = (n64FlashErase == 0);'
        nc='void selectN64(unsigned long sectorSize,byte bufferSize){'+sel+'}\n'
        nc+='bool selectErase(byte n64FlashErase){bool selectedErase=false;'+erase+'return selectedErase;}\n'
        cpp=d/(label+'.cpp');exe=d/label
        cpp.write_text(common+gb+gba+nc+main)
        subprocess.run(['g++','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    x,y=results
    assert len(x)==len(y)==1010,(len(x),len(y))
    diffs=[(i,a,b) for i,(a,b) in enumerate(zip(x,y),1) if a!=b]
    for row in diffs[:12]:print('FAIL',*row)
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(x)} GB, GBA and N64 repro comparisons.')
