// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdRomPairPipeline.h"
#include "SdWritePrefetch.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <vector>

static uint32_t crcByte(uint32_t crc, uint8_t value) {
  crc ^= value;
  for (int i=0;i<8;++i) crc=(crc>>1)^((crc&1)?0xedb88320UL:0);
  return crc;
}
static uint8_t rom(uint32_t address) { return uint8_t(address*13+(address>>8)*7+(address>>16)*3); }
struct Bus {
  bool busy=false;
  unsigned bytes=0;
  std::vector<uint8_t> wire;
  void start(uint8_t value){assert(!busy);busy=true;wire.push_back(value);++bytes;}
  void wait(){assert(busy);busy=false;}
  void end(){assert(!busy && bytes==512);}
};
static SdFastCrcCandidate* pending;
static SdRomPairSum sumMode;
static std::vector<uint8_t> lastWire;
static void callback(const uint8_t* src,uint8_t* dst,uint32_t address){
  Bus bus;
  sdRomSendPair512(src,dst,address,*pending,sumMode,bus,[&](uint32_t a,uint8_t* p){
    assert(bus.busy && (a&1)==0);p[0]=rom(a);p[1]=rom(a+1);
  },crcByte);
  lastWire=bus.wire;
}
struct File {
  SdWritePrefetch hook;
  std::vector<uint8_t> payload;
  unsigned mode=0;
  uint32_t curPosition() const {return payload.size();}
  size_t write(const uint8_t* data,size_t n){
    if(mode==3){payload.insert(payload.end(),data,data+n-1);return n-1;}
    if(mode!=1){bool hit=hook.send(data,n);if(hit)assert(std::equal(lastWire.begin(),lastWire.end(),data));}
    if(mode==2)assert(!hook.send(data,n));
    payload.insert(payload.end(),data,data+n);return n;
  }
};
static uint32_t update(const uint8_t* p,uint32_t crc,uint16_t& sum,SdRomPairSum mode){
  sum=0;
  for(unsigned i=0;i<512;i+=2){crc=crcByte(crc,p[i]);crc=crcByte(crc,p[i+1]);if(mode==SD_PAIR_BYTES)sum+=p[i]+p[i+1];else if(mode==SD_PAIR_BE16)sum+=(uint16_t(p[i])<<8)|p[i+1];}
  return crc;
}
int main(){
  unsigned cases=0, failures=0;
  for(auto mode:{SD_PAIR_NONE,SD_PAIR_BYTES,SD_PAIR_BE16})for(unsigned region:{512,1024,16384,32768,65536})for(unsigned miss:{0,1,2,5}){
    File f;SdRomFastStream stream;stream.reset();stream.total=region*3;
    SdRomPairPipeline p;uint8_t a[512],b[512];p.extra=b;sumMode=mode;
    uint32_t expectedFused=0,expectedMisses=0;
    for(unsigned bank=0;bank<3;++bank){
      p.resetBank(a);
      uint32_t start=uint32_t(bank)*0x20000UL;
      for(unsigned offset=0;offset<region;offset+=512){
        if(!p.ready)for(unsigned i=0;i<512;++i)p.data[i]=rom(start+offset+i);
        for(unsigned i=0;i<512;++i)assert(p.data[i]==rom(start+offset+i));
        f.mode=miss==0?0:miss==1?1:miss==2?2:((offset/512)%5==0?1:0);
        bool more=offset+512<region;
        auto arm=[&](const uint8_t* src,uint8_t* dst,uint32_t addr,SdFastCrcCandidate& candidate){pending=&candidate;f.hook.arm(src,dst,addr,callback);};
        auto finish=[&](size_t n){bool result=f.hook.finish(n);pending=nullptr;return result;};
        assert(p.write(f,stream,a,start+offset+512,more,mode,arm,finish,update));
        if(more){if(f.mode==0)++expectedFused;else ++expectedMisses;}
#if !defined(OPTION_VERBOSE_PROFILE) || OPTION_VERBOSE_PROFILE
        assert(p.fused==expectedFused&&p.misses==expectedMisses);
#endif
        assert(!pending);
      }
      assert(!p.ready);
    }
    uint32_t crc=0xffffffffUL;uint16_t sum=0;
    for(unsigned i=0;i<f.payload.size();i+=2){uint8_t hi=f.payload[i],lo=f.payload[i+1];crc=crcByte(crc,hi);crc=crcByte(crc,lo);if(mode==SD_PAIR_BYTES)sum+=hi+lo;else if(mode==SD_PAIR_BE16&&i>=512)sum+=(uint16_t(hi)<<8)|lo;}
    assert(stream.complete(stream.total)&&stream.raw==crc&&stream.sum==sum);++cases;
  }
  for(unsigned fail=0;fail<4;++fail){File f;SdRomFastStream s;s.reset();s.total=1024;SdRomPairPipeline p;uint8_t a[512]={},b[512];p.extra=b;p.resetBank(a);sumMode=SD_PAIR_BYTES;
    if(fail==0)f.mode=3;else if(fail==1)f.payload.push_back(0);else if(fail==2)s.total=0;else p.extra=nullptr;
    auto arm=[&](const uint8_t* src,uint8_t* dst,uint32_t addr,SdFastCrcCandidate& candidate){pending=&candidate;f.hook.arm(src,dst,addr,callback);};
    auto finish=[&](size_t n){bool result=f.hook.finish(n);pending=nullptr;return result;};
    assert(!p.write(f,s,a,512,true,SD_PAIR_BYTES,arm,finish,update));assert(s.bytes==0&&s.raw==0xffffffffUL&&s.sum==0&&!pending);++failures;
  }
  std::printf("PASS: %u full pipeline streams, %u failure cases\n",cases,failures);
}
