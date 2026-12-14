"""Round 4: compare actual extracted cartridge command, bank and write-buffer traces."""
import pathlib
import re
import subprocess
import sys
import tempfile

BASE, HEAD = sys.argv[1:]
def read(ref, f):
    return subprocess.check_output(['git','show',f'{ref}:Cart_Reader/{f}'], text=True)
def span(s, a, b):
    i=s.index(a)
    return s[i:s.index(b,i+len(a))]
def body(s, marker):
    i=s.index(marker)+len(marker)-1
    assert s[i]=='{'
    j=i+1
    depth=1
    while depth:
        if s[j]=='{': depth+=1
        if s[j]=='}': depth-=1
        j+=1
    return s[i+1:j-1]
def definition(s, marker):
    return marker+body(s,marker)+'}'

common=r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
using byte=uint8_t;
using word=uint16_t;
byte sdBuffer[512], writeBuffer[1024], audioWE, PORTH;
uint64_t hash, events;
unsigned polls;
word status;
void evt(unsigned kind, uint64_t a=0,uint64_t b=0,uint64_t c=0) {
    if (++events > 3000000) std::abort();
    for(uint64_t v : {uint64_t(kind),a,b,c}) {hash^=v; hash*=0x100000001b3ULL;}
}
void reset() {
    events=polls=0; hash=0xcbf29ce484222325ULL;
    for(unsigned i=0;i<512;i++) sdBuffer[i]=byte(i*17+(i>>3));
    for(unsigned i=0;i<1024;i++) writeBuffer[i]=byte(i*13+(i>>2));
}
void result(uint64_t v=0) {printf("%llu %016llx %llu\n",(unsigned long long)events,(unsigned long long)hash,(unsigned long long)v);}
void writeByte_GB(word a,byte b,byte c) {evt(1,a,b,c);}
void writeGBRegister6000(byte a) {evt(2,a);}
void writeGBRegister4000(byte a) {evt(3,a);}
void writeGBRegister2000(byte a) {evt(4,a);}
static void writeReproPage_GB(word a,byte c) {evt(5,a,c);}
void draw_progressbar(uint32_t a,uint32_t b) {evt(6,a,b);}
void writeWord_GBA(unsigned long a,word b) {evt(7,a,b);polls=0;}
word readWord_GBA(unsigned long a) {word v=(polls++%3==2)?0x80:0;evt(8,a,v);return v;}
void writeBank_SFM(word a,unsigned long b,byte c) {evt(9,a,b,c);}
'''

main=r'''
int main() {
    for(byte audio : {byte(0),byte(1)}) {
      audioWE=audio;
      for(byte c : {byte(0),byte(1),byte(2),byte(3),byte(255)}) {
        for(byte cmd : {byte(0x90),byte(0x80),byte(0xa0),byte(0xf0)}) {
          reset(); sendFlashCommand_GB(cmd,c); result();
        }
      }
    }
    for(word bank : {word(0),word(1),word(31),word(32),word(33),word(64),word(96),word(127),word(128),word(255)}) {
      reset(); result(bankGB(bank));
    }
    for(word start : {word(0),word(0x4000)}) {
      for(word end : {word(0x4000),word(0x8000)}) {
        for(byte c : {byte(0),byte(1),byte(2)}) {
          reset(); result(rangeGB(start,end,c));
        }
      }
    }
    for(unsigned long a : {0UL,0x8000UL,0x1ffffUL,0x1ffc000UL}) {
      reset(); eraseGBA(a); result();
      for(int offset : {0,64,448}) {
        reset(); bufferGBA(a,offset,true); result();
      }
      reset(); bufferGBA(a,0,false); result();
    }
    for(int bank : {0,1,0x80,0xc0,0xff}) {
      for(bool hi : {false,true}) {
        reset(); sfmWrite(bank,hi); result();
        reset(); sfmErase(bank,hi); result();
      }
    }
}
'''

with tempfile.TemporaryDirectory() as d:
    d=pathlib.Path(d)
    outputs=[]
    for label,ref in [('base',BASE),('candidate',HEAD)]:
        g,a,s=(read(ref,f) for f in ('GB.ino','GBA.ino','SFM.ino'))
        gb=definition(g,'void sendFlashCommand_GB(byte cmd, byte commandSet) {')+'\n'
        if label=='base':
            write_gb=span(g,'void writeFlash_GB(byte MBC, byte commandSet, boolean flashErase) {','// Verify flashrom')
            bank=span(write_gb,'        // Banking Mode','\n\n        while (currAddr <= endAddr)')
            loop=body(write_gb,'while (currAddr <= endAddr) {')
            gb+='word bankGB(word currBank) { word currAddr,endAddr;\n'+bank+'\nreturn currAddr; }\n'
            gb+='uint32_t rangeGB(word currAddr,word end,byte commandSet) { word endAddr=end-1; uint32_t processedProgressBar=7,totalProgressBar=0x12345;\nwhile(currAddr<=endAddr){'+loop+'}\nreturn (uint32_t(currAddr)<<16) ^ processedProgressBar; }\n'
            intel=span(a,'void writeIntel4000_GBA() {','// Share the AMD')
            x=body(intel,'for (int currWriteBuffer = 0; currWriteBuffer < 512; currWriteBuffer += 64) {')
            y=span(a,'          // Buffered program command\n          writeWord_GBA(currBlock + currSector + currWriteBuffer, 0xEA);','\n        }\n        processedProgressBar')
            z=span(a,'        // Unlock Sector\n        writeWord_GBA(currBlock + currSector, 0x60);','\n        // Blink led')
            gba='void bufferGBA(unsigned long address,int offset,bool unlock){ unsigned long currBlock=address,currSdBuffer=0,currSector=0; if(unlock){int currWriteBuffer=offset;\n'+x+'\n}else{unsigned long currWriteBuffer=0;\n'+y+'\n}}\n'
            gba+='void eraseGBA(unsigned long currBlock){unsigned long currSector=0;\n'+z+'\n}\n'
            sf=span(s,'void writeFlash_SFM(int startBank, uint32_t pos) {','// Delay between write operations')
            commands=re.findall(r'(?m)^          writeBank_SFM\([^\n]+\);\n          writeBank_SFM\([^\n]+\);\n          writeBank_SFM\([^\n]+\);',sf)
            assert len(commands)==2
            sfm='void sfmWrite(int startBank,bool hi){if(hi){\n'+commands[0]+'\n}else{\n'+commands[1]+'\n}}\n'
            er=span(s,'void eraseFlash_SFM(int startBank) {','// Check if an erase succeeded')
            cmds=re.findall(r'(?m)(?:^    writeBank_SFM\([^\n]+\);\n?){6}',er)
            assert len(cmds)==2
            sfm+='void sfmErase(int startBank,bool hi){if(hi){\n'+cmds[0]+'\n}else{\n'+cmds[1]+'\n}}\n'
        else:
            gb+=definition(g,'static word selectReproMbc1BankR4_GB(word bank) {')+'\n'
            gb+=definition(g,'static void writeReproRangeR4_GB(word& address, word end, byte commandSet, uint32_t& processed, uint32_t total) {')+'\n'
            gb+='word bankGB(word bank){return selectReproMbc1BankR4_GB(bank);}\nuint32_t rangeGB(word address,word end,byte c){uint32_t p=7; writeReproRangeR4_GB(address,end,c,p,0x12345);return (uint32_t(address)<<16)^p;}\n'
            gba=definition(a,'static void eraseIntelBlock_GBA(unsigned long currBlock) {')+'\n'+definition(a,'static void programIntelBufferR4_GBA(unsigned long address, const byte* data, word count, bool unlock) {')+'\n'
            gba+='void eraseGBA(unsigned long a){eraseIntelBlock_GBA(a);}\nvoid bufferGBA(unsigned long a,int offset,bool unlock){programIntelBufferR4_GBA(a+offset,unlock?sdBuffer+offset:writeBuffer,unlock?64:1024,unlock);}\n'
            sfm=definition(s,'static void sendReproCommandR4_SFM(int startBank, byte command, bool hirom) {')+'\n'
            sfm+='void sfmWrite(int bank,bool hi){sendReproCommandR4_SFM(bank,0xa0,hi);}\nvoid sfmErase(int bank,bool hi){sendReproCommandR4_SFM(bank,0x80,hi);sendReproCommandR4_SFM(bank,0x10,hi);}\n'
        cpp=d/(label+'.cpp')
        exe=d/label
        cpp.write_text(common+gb+gba+sfm+main)
        subprocess.run(['g++','-std=c++17','-O2','-Wall','-Wextra',str(cpp),'-o',str(exe)],check=True)
        outputs.append(subprocess.check_output([str(exe)],text=True,timeout=60).splitlines())
    a,b=outputs
    assert len(a)==len(b)==102, (len(a),len(b))
    diff=[(i,x,y) for i,(x,y) in enumerate(zip(a,b),1) if x!=y]
    for i,x,y in diff[:12]: print(f'FAIL case {i}: {x} != {y}')
    assert not diff, f'{len(diff)} operation-trace mismatches'
    print(f'PASS: {len(a)} GB bank/range/command, GBA Intel buffer/erase and SFM command traces.')
