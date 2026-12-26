"""Check CFI detection (including upper bits, swapped signatures and fallback), GB chip labels, GBA dispatch."""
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
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;using word=uint16_t;using boolean=bool;
using __FlashStringHelper=char;
#define F(s) s
#define FS(s) #s
bool flashX16Mode,flashSwitchLastBits;
word flashBanks,flashid;
byte romType,totalChipsCFI;
unsigned long chipIdLowCFI[2],chipIdHighCFI[2],flashSizeCFI[2];
char flashid_str[8];
unsigned mode,q8,q16,fall,mdKind;
uint64_t hash,events;
void evt(unsigned t,uint64_t a=0,uint64_t b=0){
 for(uint64_t v:{uint64_t(t),a,b}){hash^=v;hash*=0x100000001b3ULL;}
 ++events;
}
void reset(){hash=0xcbf29ce484222325ULL;events=mode=0;flashX16Mode=true;flashSwitchLastBits=true;flashBanks=123;totalChipsCFI=0;memset(chipIdLowCFI,0,sizeof chipIdLowCFI);memset(chipIdHighCFI,0,sizeof chipIdHighCFI);memset(flashSizeCFI,0,sizeof flashSizeCFI);}
void result(){printf("%llu %016llx %u %u %u %u %lu %lu\n",(unsigned long long)events,(unsigned long long)hash,flashX16Mode,flashSwitchLastBits,unsigned(flashBanks),unsigned(totalChipsCFI),flashSizeCFI[0],flashSizeCFI[1]);}
void println_Msg(const char* s){evt(1);while(*s)evt(2,byte(*s++));}
void print_Msg(const char* s){evt(3);while(*s)evt(4,byte(*s++));}
void print_Msg(unsigned long x){evt(5,x);}
void print_FatalError(const char* s){evt(6);println_Msg(s);}
void display_Clear(){evt(7);}
void display_Update(){evt(8);}
void updateDisplayAndWait(){evt(9);}
void writeGBRegister6000(byte x){evt(10,x);}
void writeGBRegister2000(byte x){evt(11,x);}
void writeGBRegister3000(byte x){evt(12,x);}
void startCFIMode(bool x){mode=x;evt(13,x);}
word sig(unsigned k,unsigned i){
 static const word vals[][3]={{0,0,0},{0x51,0x52,0x59},{0x52,0x51,0x5a},{0x51,0x52,0x58},{0x151,0x52,0x59},{0x51,0x152,0x59},{0x51,0x52,0x159},{0xffff,0xffff,0xffff}};
 return vals[k][i];
}
byte readByte_GB(word a){unsigned k=a>=0x20?q8:mode?fall:q16;unsigned i=a>=0x20?(a-0x20)/2:a-0x10;byte v=byte(sig(k,i));evt(14,a,v);return v;}
byte readByteCompensated(word a){evt(15,a);return 17;}
void writeByteCompensated(word a,byte b){evt(16,a,b);}
void delay(unsigned long x){evt(17,x);}
void startCFIMode_MD(byte c){evt(18,c);}
void dataIn_MD(){evt(19);}
word readFlashCFI_MD(byte c,unsigned long a){word v=a>=0x10&&a<=0x12?sig(mdKind,a-0x10):a==0x27?20:word(0x11+c*0x10+a);evt(20,a,v);return v;}
void resetFlashCFIChip_MD(byte c){evt(21,c);}
void formatFlashId(){sprintf(flashid_str,"%04X",unsigned(flashid));evt(22,flashid);}
void showFlashBankCount_GB(const char* s){evt(23);println_Msg(s);}
byte selectBlockNumber(bool x){evt(24,x);return 7;}
void showErasingAndUpdate(){evt(25);}
void eraseIntel4000_GBA(){evt(26);}
void eraseIntel4400_GBA(){evt(27);}
void resetIntel_GBA(unsigned long x){evt(28,x);}
void erase369in1(byte x){evt(29,x);}
void reset369in1(){evt(30);}
void sectorEraseMX29GL128E_GBA(){evt(31);}
void sectorEraseMSP55LV128_GBA(){evt(32);}
void showWritingFilePath(){evt(33);}
void writeIntel4000_GBA(){evt(34);}
void write369in1(byte x){evt(35,x);}
void writeMX29GL128E_GBA(){evt(36);}
void writeMSP55LV128_GBA(){evt(37);}
'''
main=r'''
int main(){
 for(q8=0;q8<8;q8++)for(q16=0;q16<8;q16++)for(fall=0;fall<8;fall++){reset();identifyCFI_GB();result();}
 for(mdKind=0;mdKind<8;mdKind++)for(byte c:{byte(0),byte(1)})for(bool same:{false,true}){
  reset();if(same){chipIdHighCFI[0]=((0x11+c*0x10+0x61UL)<<16)|(0x11+c*0x10+0x62UL);chipIdLowCFI[0]=((0x11+c*0x10+0x63UL)<<16)|(0x11+c*0x10+0x64UL);}
  evt(38,identifyFlashCFIChip_MD(c));result();
 }
 for(word id:{word(0),word(0x04D4),word(0x0141),word(0x01AD),word(0x04AD),word(0x01D5),word(0xBFB7),word(0xBFB6),word(0xBFB5),word(0x01D2),word(0x01D8),word(0xffff)}){reset();flashid=id;showGB();result();}
 for(word id:{word(0),word(0x8802),word(0x8816),word(0x8812),word(0x227E),word(0xffff)})
  for(unsigned type=0;type<256;type++)for(bool opt:{false,true}){reset();flashid=id;romType=type;dispatchGBA(opt);result();}
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d);out=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,m,f,a=(read(ref,x) for x in ('GB.ino','MD.ino','FLASH.ino','GBA.ino'))
        if label=='base':
            cfi=fn(f,'static bool applyCFIQueryMode(const char* cfiQRYx8, const char* cfiQRYx16) {')+'\n'
            show=span(g,'    if (flashid == 0x04D4) {','    // Reset flash')
            dispatch=span(a,'      // Erase needed sectors\n      if (flashid == 0x8802) {','      // Close the file:')
        else:
            cfi=fn(f,'static byte reproCfiKindR10(word q, word r, word y) {')+'\n'+fn(f,'static bool applyReproCfiModeR10(byte x8, byte x16) {')+'\n'
            show=span(g,'    const __FlashStringHelper* chipName = nullptr;','    // Reset flash')
            dispatch=span(a,'      // Select the 369-in-1 block before showing the erase caption.','      // Close the file:')
        if 'formatFixedHex(cfiID,' in m:
            cfi+=fn(read(ref,'Cart_Reader.ino'),'void __attribute__((noinline)) formatFixedHex(char* dest, uint32_t value, uint8_t digits) {')+'\n'
        code=common+cfi+fn(g,'void identifyCFI_GB() {')+'\n'+fn(m,'bool identifyFlashCFIChip_MD(byte currChip) {')+'\n'
        code+='void showGB(){'+show+'}\nvoid dispatchGBA(bool option){byte blockNum=0;'+dispatch+'}\n'+main
        cpp=d/(label+'.cpp');exe=d/label
        cpp.write_text(code)
        subprocess.run(['g++','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        out.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    x,y=out
    assert len(x)==len(y)==3628,(len(x),len(y))
    diffs=[(i,a,b) for i,(a,b) in enumerate(zip(x,y),1) if a!=b]
    for row in diffs[:12]:print('FAIL',*row)
    assert not diffs,f'{len(diffs)} operation trace mismatches'
    print(f'PASS: {len(x)} CFI, GB chip display and GBA repro dispatch comparisons.')
