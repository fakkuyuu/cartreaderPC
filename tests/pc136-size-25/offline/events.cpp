// Host-only. No connection to a console, card or cartridge.
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using byte=uint8_t;
using word=uint16_t;
using Event=std::array<uint32_t,3>;
using __FlashStringHelper=char;
#define FS(x) x
#define F(x) x
#define HEX 16
#define PROGMEM
#define memcmp_P memcmp
static byte sdBuffer[512],saveType,flashramType;
static bool MN63F81MPN,empty,openOk;
static unsigned long writeErrors;
static unsigned polls,page,busy;
static int identify;
static std::vector<Event> events;
static void event(uint32_t op,uint32_t a=0,uint32_t b=0) {
  events.push_back({op,a,b});
  assert(events.size()<300000);
}
namespace SharedFlashText {
const char textSaveSizeLabel[]="Save size: ";
const char textBytes[]=" bytes";
}
struct File {
  int result;
  uint32_t size;
  size_t written;
  int read(){event(1);return result;}
  uint32_t fileSize(){event(2);return size;}
  int read(void* ptr,size_t count){assert(ptr==sdBuffer);event(3,count);return result;}
  size_t write(const byte* ptr,size_t count){assert(ptr==sdBuffer);event(4,count);return written;}
  void print(const char* s){event(5,std::strlen(s),s[0]);}
  void print(uint32_t val){event(6,val);}
  void println(const char* s){event(7,std::strlen(s),s[0]);}
} myFile;
struct Port {
  void operator|=(int v){assert(v==2);event(8,v);}
} PORTC;
void setAddress_N64(unsigned long v){event(9,v);}
void writeWord_N64(word val){event(10,val);}
void delay(unsigned long ms){event(11,ms);}
template<unsigned ms> void fixedDelayMs(){delay(ms);}
void readSdBuffer128(){
  assert(page<1024);
  for(int i=0;i<128;i++)sdBuffer[i]=byte(page*3+i);
  event(12,page++);
}
void readN64WordsToBuffer(word len){
  assert(len==8);
  const byte prefix[]={0x11,0x11,0x80,1,0,0xc2,0,0x1d};
  std::memcpy(sdBuffer,prefix,8);
  if(flashramType==2)sdBuffer[7]=0x1e;
  else if(MN63F81MPN){sdBuffer[5]=0x32;sdBuffer[7]=0xf1;}
  if(identify>=0)sdBuffer[7]=byte(identify);
  else if(polls++%(busy+1)<busy)sdBuffer[1]=0;
  event(13,sdBuffer[1],sdBuffer[7]);
}
void readSram(unsigned long len,byte type){event(14,len,type);}
unsigned long verifySram(unsigned long len,byte type){event(15,len,type);return 31;}
void compareSram_N64(unsigned long len,byte type,bool blank){assert(blank);event(16,len,type);writeErrors=empty?0:7;}
void showOkAndUpdate(){event(17);}
void printLineAndRefresh(const char* s){event(18,std::strlen(s));}
void appendSelectedFilePath(){event(19);}
void showWritingFilePath(){event(20);}
bool openSelectedFileForRead(){event(21);return openOk;}
void print_Msg(const char* s){event(22,std::strlen(s));}
void print_Msg(byte b,int radix=10){event(23,b,radix);}
void printAndRefresh(const char* s){event(24,std::strlen(s));}
void printEmptyRamLine(){event(25);}
void closeCurrentFile(){event(26);}
void fatalSdError(){event(27);}
void fatalSaveTypeN64(){event(28);}
void showEraseLabelAndUpdate(){event(29);}
void println_Msg(const char* s){event(30,std::strlen(s));}
void printBlankLine(){event(31);}
void print_FatalError(const char* s){event(32,std::strlen(s));}
#define FSTRING_SPACE " "
#include "selected.h"

static std::vector<Event> trace(bool newer,int variant,int mode,int id=-1) {
  identify=id;
  saveType=mode==1?0:4;
  flashramType=variant==1?2:1;
  MN63F81MPN=variant==2;
  polls=page=0;
  openOk=mode!=2;
  empty=mode!=3;
  writeErrors=0;
  events.clear();
  if(identify>=0) {
    if(newer)candidate::getFramType();else original::getFramType();
    event(33,flashramType,MN63F81MPN);
  } else {
    if(newer){
      candidate::writeFram(flashramType);
      candidate::readFram(flashramType);
      assert(candidate::verifyFram(flashramType)==31);
    }else{
      original::writeFram(flashramType);
      original::readFram(flashramType);
      assert(original::verifyFram(flashramType)==31);
    }
    assert(page==((saveType==4 && openOk)?1024u:0u));
    assert(polls==(saveType==4?(8u+page)*(busy+1):0u));
    unsigned writes=0,erases=0;
    for(size_t i=0;i+2<events.size();++i) {
      if(events[i][0]!=9 || events[i][1]!=0x08010000)continue;
      assert(events[i+1][0]==10 && events[i+2][0]==10);
      auto op=events[i+1][1],arg=events[i+2][1];
      if(op==0xa500){assert(arg==writes);++writes;}
      else if(op==0x4b00){assert(arg==127+erases*128);++erases;}
      else assert(!arg);
    }
    assert(writes==page && erases==(saveType==4?8u:0u));
  }
  return events;
}

int main() {
  for(int type=0;type<3;type++){
    for(busy=0;busy<=2;++busy)for(int mode=0;mode<4;mode++){
      const auto old=trace(false,type,mode);
      assert(trace(true,type,mode)==old);
    }
    for(int id=0;id<256;++id){
      const auto old=trace(false,type,0,id);
      assert(trace(true,type,0,id)==old);
    }
  }
  for(int result=-1;result<256;++result){
    myFile.result=result;events.clear();
    assert(readCurrentFileByte()==result && events.size()==1 && events[0][0]==1);
  }
  for(size_t n=0;n<=512;++n)for(int r=-1;r<=int(n);++r){
    events.clear();myFile.result=r;myFile.written=r<0?0:r;
    assert(readIntoSdBuffer(n)==r);
    assert(writeFromSdBuffer(n)==myFile.written);
    assert(events.size()==2 && events[0]==(Event{3,uint32_t(n),0}) && events[1]==(Event{4,uint32_t(n),0}));
  }
  for(uint32_t size:{0u,1u,65535u,65536u,0xffffffffu}){
    events.clear();myFile.size=size;
    assert(currentFileLength()==size);
    writeDumpField("Header","data");writeDumpSizeLine(size);
    const std::vector<Event> want={{2,0,0},{5,6,'H'},{7,4,'d'},{5,11,'S'},{6,size,0},{7,6,' '}};
    assert(events==want);
  }
  for(unsigned i=0;i<256;++i){
    events.clear();shortDelayMs(i);
    assert(events.size()==1 && events[0]==(Event{11,i,0}));
  }
  puts("PASS FlashRAM 36 transfers/error cases + 768 identification cases, file reads/writes, reports and waits");
}
