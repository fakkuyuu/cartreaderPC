"""Round 5: compare GB Memory write-only commands and N64 flash detection/reset."""
import pathlib
import subprocess
import sys
import tempfile
BASE, HEAD = sys.argv[1:]
def read(ref, file):
    return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{file}'], text=True)
def span(s,a,b):
    i=s.index(a)
    return s[i:s.index(b,i+len(a))]
def func(s, marker):
    i=s.index(marker)+len(marker)-1
    assert s[i]=='{'
    j=i+1
    depth=1
    while depth:
        if s[j]=='{': depth+=1
        if s[j]=='}': depth-=1
        j+=1
    return s[s.index(marker):j]
common=r'''
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;
using word=uint16_t;
uint64_t hash,events;
unsigned reads, polls;
word flashid, cartSize, initialId, secondaryId, secondId;
char vendorID[16],cartID[16],flashid_str[16];
unsigned long romBase=0x10000000UL,lastAddr;
void evt(unsigned t,uint64_t a=0,uint64_t b=0,uint64_t c=0){
  if(++events>1000000)std::abort();
  for(uint64_t v:{uint64_t(t),a,b,c}){hash^=v;hash*=0x100000001b3ULL;}
}
void reset(){hash=0xcbf29ce484222325ULL;events=reads=polls=lastAddr=0;flashid=cartSize=0;memset(vendorID,0,sizeof vendorID);memset(cartID,0,sizeof cartID);memset(flashid_str,0,sizeof flashid_str);}
void result(){printf("%llu %016llx %04x %u %s %s %s\n",(unsigned long long)events,(unsigned long long)hash,unsigned(flashid),unsigned(cartSize),vendorID,cartID,flashid_str);}
void send_GBM(byte c){evt(1,c);}
void send_GBM(byte c,word a,byte d){evt(2,c,a,d);}
void writeByte_GBM(word a,byte d){evt(3,a,d);}
byte readByte_GBM(word a){byte d=(polls++%3==2)?0x80:0;evt(4,a,d);return d;}
void setAddress_N64(unsigned long a){lastAddr=a;evt(5,a);}
void writeWord_N64(word v){evt(6,v);}
void delay(unsigned long n){evt(7,n);}
word readWord_N64(){
  word v;
  switch(reads++){
    case 0:v=0xC2;break;case 1:v=initialId;break;
    case 2:v=secondaryId>>8;break;case 3:v=secondaryId&0xff;break;
    case 4:v=0xC2;break;case 5:v=secondId;break;
    default:v=0xffff;break;
  }
  evt(8,v);return v;
}
void formatFixedHex(char* s,word v,int n){snprintf(s,n+1,"%0*X",n,unsigned(v));}
void formatFlashId(){formatFixedHex(flashid_str,flashid,4);}
#define F(x) x
void print_FatalError(const char*){evt(9);}
'''
main=r'''
int main(){
  reset(); gbInit(); result();
  for(byte b:{byte(0),byte(1),byte(2),byte(31),byte(63),byte(255)}){reset();gbBank(b);result();}
  for(bool mapping:{false,true}){reset();gbErase(mapping);result();}
  for(unsigned long a:{0UL,0x10000000UL,0x12000000UL}){
    reset();resetMSP55LV100_N64(a);result();
    reset();resetFlashrom_N64(a);result();
  }
  for(word id:{word(0x227e),word(0x22c9),word(0x22cb),word(0x8816),word(0x1240),word(0x0000),word(0x7e7e)}){
    for(word sub:{word(0x2201),word(0x2301),word(0x2100),word(0x2101),word(0x3901),word(0x1240),word(0x0000)}){
      for(word second:{word(0x227e),word(0x22c9),word(0x22cb),word(0x8813),word(0x7e7e),word(0xffff)}){
        reset();initialId=id;secondaryId=sub;secondId=second;idFlashrom_N64();result();
      }
    }
  }
}
'''
with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d); results=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,n=(read(ref,f) for f in ('GBM.ino','N64.ino'))
        if label=='base':
            init=span(g,'    // Enable access to ports 0120h\n    send_GBM(0x09);\n    // Enable write','    // Unprotect sector 0\n    unlockGbmDirectWriteP51(0x40);')
            bank=span(g,'        // Enable access to ports 0x120 and 0x2100\n        send_GBM(0x09);','        // Write flash buffer command')
            bank=bank.replace('writeByte_GBM(0x2100, 0x1);','writeByte_GBM(0x2100, bank);')
            erase1=span(g,'  // Send erase command\n  send_GBM(0x0F, 0x5555, 0xaa);','  // Reset flashrom\n  resetFlash_GBM();')
            erase2=span(g,'  // Send erase command\n  send_GBM(0x0F, 0x5555, 0xAA);','  // Reset flashrom\n  resetFlash_GBM();')
            gb='void gbInit(){'+init+'}\nvoid gbBank(byte bank){'+bank+'}\nvoid gbErase(bool mapping){if(mapping){'+erase2+'}else{'+erase1+'}}\n'
            nc=span(n,'// Reset to read mode\nvoid resetIntel4400_N64() {','// Erase Intel flashrom')
        else:
            gb=func(g,'static void prepareGbmWriteR5() {')+'\n'+func(g,'static void selectGbmWriteBankR5(byte bank) {')+'\n'+func(g,'static void eraseGbmCommandR5(byte command1, byte command2) {')+'\n'
            gb+='void gbInit(){prepareGbmWriteR5();}\nvoid gbBank(byte bank){selectGbmWriteBankR5(bank);}\nvoid gbErase(bool mapping){if(mapping)eraseGbmCommandR5(0x60,0x04);else eraseGbmCommandR5(0x80,0x10);}\n'
            nc=span(n,'// Reset to read mode\nvoid resetIntel4400_N64() {','// Erase Intel flashrom')
        cpp=d/(label+'.cpp'); exe=d/label
        libs=[]
        if 'formatText_P(' in nc:
            # Exercise the actual formatter for N64 IDs. Only AVR storage and libc primitives are shimmed.
            (d/'CompactText.h').write_text(read(ref,'CompactText.h'))
            (d/'CompactText.cpp').write_text(read(ref,'CompactText.cpp'))
            nc='#include <avr/pgmspace.h>\n#include "CompactText.h"\n'+nc
            libs=['-I.github/scripts/pc136-host',str(d/'CompactText.cpp')]
        cpp.write_text(common+gb+nc+main)
        subprocess.run(['g++','-include','Cart_Reader/CompactState.h','-include','Cart_Reader/PackedMessages.h','-std=c++17','-O2','-Wall','-Wextra',*libs,str(cpp),'-o',str(exe)],check=True)
        results.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    a,b=results
    assert len(a)==len(b)==309, (len(a),len(b))
    diff=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for i,x,y in diff[:12]:print(f'FAIL case {i}: {x} != {y}')
    assert not diff,f'{len(diff)} operation trace mismatches'
    print(f'PASS: {len(a)} GB Memory write and N64 ID/reset traces.')
