"""Round 11: preserve MD/NES menu actions, GB Memory erase commands and N64 chip labels."""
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
#include <cstring>
#include <initializer_list>
using byte=uint8_t;using word=uint16_t;using __FlashStringHelper=char;
#define F(s) s
#define FS(s) #s
uint64_t hash,events;
word flashid;
unsigned long flashSize,cartSize;
byte mode,PORTH;
word mapper;
char flashid_str[16],cartID[16];
unsigned polls;
constexpr byte CORE_MD_CART=3;
void evt(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0){
 ++events;for(uint64_t v:{uint64_t(t),a,b,c}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=polls=0;mode=0;PORTH=0xff;flashSize=0;}
void result(){printf("%llu %016llx %u %u %lu\n",(unsigned long long)events,(unsigned long long)hash,unsigned(mode),unsigned(PORTH),flashSize);}
void println_Msg(const char*s){evt(1);while(*s)evt(2,byte(*s++));}
void println_Msg(unsigned x){evt(3,x);}
void print_Msg(const char*s){evt(4);while(*s)evt(5,byte(*s++));}
void print_FatalError(const char*s){evt(6);println_Msg(s);}
void display_Clear(){evt(7);}
void display_Update(){evt(8);}
void promptAndWaitForButton(){evt(9);}
void prepareCartP21_MD(){evt(10);}
void browseRootFileAndClear(){evt(11);}
void appendSelectedFilePath(){evt(12);}
void resetFlash_MD(){evt(13,PORTH);}
void idFlash_MD(){evt(14,PORTH);}
void eraseFlash_MD(){evt(15,PORTH);}
void blankcheck_MD(){evt(16);}
void write29F1610_MD(){evt(17);}
void write29GL_MD(){evt(18);}
void delay(unsigned long x){evt(19,x);}
void verifyFlash_MD(){evt(20);}
void enableSram_MD(byte x){evt(21,x,PORTH);}
void identifyFlashCFI_MD(){evt(22);}
void eraseFlashCFI_MD(){evt(23);}
void writeCFI_MD(){evt(24);}
void resetFlashCFI_MD(){evt(25);}
void verifyFlashCFI_MD(){evt(26);}
void writeFLASH(){evt(27);}
void resetROM(){evt(28);}
void A29040B_writeFLASH(){evt(29);}
void updateDisplayAndWait(){evt(30);}
void printBlankLine(){evt(31);}
void showPressButtonAndUpdate(){evt(32);}
void wait(){evt(33);}
void send_GBM(byte cmd){evt(34,cmd);}
void send_GBM(byte cmd,word a,byte d){evt(35,cmd,a,d);}
byte readByte_GBM(word a){byte v=(polls++%3==2)?0x80:0;evt(36,a,v);return v;}
void resetFlash_GBM(){evt(37);}
'''
main=r'''
int main(){
 strcpy(flashid_str,"TEST");
 for(byte dev:{byte(2),byte(3)})for(word id:{word(0),word(0xc2f1),word(0x017e),word(0xffff)}){
  reset();flashid=id;menuMD(dev);result();
 }
 for(byte a:{byte(0),byte(1)})for(unsigned m=0;m<256;m++){
  reset();mapper=m;menuNES(a);result();
 }
 reset();eraseFlash_GBM();result();
 reset();eraseMapping_GBM();result();
 for(word id:{word(0),word(0x227e),word(0x22c9),word(0x22cb),word(0x8816),word(0x8813),word(0x7e7e),word(0xffff)})
  for(const char* sub:{"2201","2101","2100","2301","3901","CONF",""})
   for(unsigned long size:{0UL,8UL,16UL,32UL,64UL}){
    reset();flashid=id;strcpy(cartID,sub);cartSize=size;labelN64();result();
   }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);out=[]
    for ref in (BASE,HEAD):
        m,n,g,k=(read(ref,x) for x in ('MD.ino','NES.ino','GBM.ino','N64.ino'))
        md=span(m,'#ifdef ENABLE_FLASH\n    case 2:\n','\n#endif\n\n    case 4:').split('\n',1)[1]
        nes=span(fn(n,'void nesFlashMenu() {'),'  switch (answer) {','    // Return to Main Menu')
        # Include the actual erase helpers/wrappers, not the blank-check or read paths.
        gb=span(g,'static void prepareGbmEraseP51() {','boolean blankcheckFlash_GBM() {')
        if ref==HEAD:gb='static void eraseGbmCommandR5(byte command1,byte command2);\n'+gb
        gb+=fn(g,'void eraseMapping_GBM() {')+'\n'
        label=span(k,'    // Print flashrom name\n' if ref==BASE else '    // Print the chip name;', '    // Print info')
        code=common+'void menuMD(byte mdDev){switch(mdDev){'+md+'}}\n'
        code+='void menuNES(byte answer){'+nes+'}}\n'+gb+'void labelN64(){'+label+'}\n'+main
        cpp=d/(ref+'.cpp');exe=d/ref
        cpp.write_text(code)
        subprocess.run(['g++','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        out.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    a,b=out
    assert len(a)==len(b)==802,(len(a),len(b))
    diffs=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for row in diffs[:12]:print('FAIL',*row)
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(a)} MD/NES menus, GB Memory erase and N64 identification comparisons.')
