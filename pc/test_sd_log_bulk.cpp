// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdLogBulk.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

static uint32_t original(const std::string& data) {
  uint32_t pos=0,last=0;
  auto read=[&]() -> int { return pos<data.size()?uint8_t(data[pos++]):-1; };
  while (pos<data.size()) {
    char prefix[5];
    prefix[0]=char(read());
    if (prefix[0]=='\r') { read(); continue; }
    for (int j=1;j<4;++j) prefix[j]=char(read());
    prefix[4]=0;
    while (pos<data.size()) { if (read()=='\r') { read(); break; } }
    if (!strncmp(prefix,"OSCR",4)) last=std::max(last,pos);
  }
  return last>=16?last-16:0;
}
struct File {
  std::string data;
  uint32_t pos=0, calls=0, writes=0;
  int failRead=-1, failWrite=-1;
  bool seekOk=true, syncOk=true;
  explicit File(std::string s="") : data(s) {}
  bool seekSet(uint32_t p) { if(!seekOk||p>data.size())return false; pos=p;return true; }
  int read(uint8_t* dst,size_t n) {
    if(int(calls++)==failRead)return -1;
    n=std::min(n,data.size()-pos);
    memcpy(dst,data.data()+pos,n);pos+=n;return int(n);
  }
  size_t write(const uint8_t* src,size_t n) {
    if(int(writes++)==failWrite)return 0;
    if(pos+n>data.size())data.resize(pos+n);
    memcpy(&data[pos],src,n);pos+=n;return n;
  }
  bool sync(){return syncOk;}
};
int main(){
  std::mt19937 rng(0x51616);
  unsigned cases=0; uint8_t buffer[512];
  auto check=[&](const std::string& data){
    File in(data),out; uint32_t start=123;
    assert(sdLogFindStart(in,buffer,uint32_t(data.size()),start));
    assert(start==original(data));
    assert(in.calls==(data.size()+511)/512);
    assert(sdLogCopy(in,out,buffer,start,uint32_t(data.size())));
    assert(out.data==data.substr(start));
    assert(out.writes==(out.data.size()+511)/512);
    ++cases;
  };
  for(unsigned n=0;n<1100;++n){
    check(std::string(n,'a')+"\r\nOSCR HW3 V15.5\r\n\r\nROM\r\n");
    check(std::string(n,'a')+"\r\nOSCR");
    check(std::string(n,'a')+"\r\nOSCR\r");
  }
  for(unsigned i=0;i<3000;++i){
    std::string s; unsigned len=rng()%1600;
    for(unsigned j=0;j<len;++j){
      const unsigned v=rng()%16;
      if(v==0)s+="OSCR";
      else if(v==1)s+="\r\n";
      else if(v==2)s+='\r';
      else if(v==3)s+='\n';
      else s+=char(rng()&255);
    }
    check(s);
  }
  for(const char* s:{"", "OSCR", "OSCR\r", "OSCR\r\n", "\r", "\r\n", "\rOSCR", "O\rCR", "OSCR\r\nOSCR\r\n", "abc\r\nOSCR\r\n"})check(s);
  check(std::string(262144,'x')+"\r\nOSCR header\r\nTail\r\n");
  for(unsigned mode=0;mode<7;++mode){
    File in(std::string(1200,'a')),out; uint32_t start=999;
    if(mode==0){in.seekOk=false;assert(!sdLogFindStart(in,buffer,1200,start));}
    if(mode==1){in.failRead=1;assert(!sdLogFindStart(in,buffer,1200,start));}
    if(mode==2){assert(!sdLogFindStart(in,buffer,1201,start));}
    if(mode==3){assert(!sdLogCopy(in,out,buffer,1201,1200));}
    if(mode==4){in.failRead=1;assert(!sdLogCopy(in,out,buffer,0,1200));}
    if(mode==5){out.failWrite=1;assert(!sdLogCopy(in,out,buffer,0,1200));}
    if(mode==6){out.syncOk=false;assert(!sdLogCopy(in,out,buffer,0,1200));}
    ++cases;
  }
  // Every append boundary, including partial OSCR prefix and CR/LF.
  for (unsigned trial=0; trial<200; ++trial) {
    std::string s;
    for (unsigned j=0; j<1200; ++j) {
      const unsigned v=rng()%16;
      if(v==0)s+="OSCR";
      else if(v==1)s+="\r\n";
      else if(v==2)s+='\r';
      else if(v==3)s+='\n';
      else s+=char(rng()&255);
    }
    File in; SdLogLastHeader cache; uint32_t start=0, scanned=0;
    for (size_t pos=0; pos<s.size();) {
      size_t count=std::min<size_t>(1+rng()%99,s.size()-pos);
      in.data.append(s,pos,count); pos+=count;
      unsigned oldCalls=in.calls;
      assert(sdLogFindStartCached(in,buffer,uint32_t(pos),start,cache,scanned));
      assert(start==original(in.data)&&scanned==count&&in.calls-oldCalls==(count+511)/512);
      ++cases;
    }
    unsigned oldCalls=in.calls;
    assert(sdLogFindStartCached(in,buffer,uint32_t(in.data.size()),start,cache,scanned));
    assert(start==original(in.data)&&!scanned&&in.calls==oldCalls);
    // Truncation, read error, retry, and reopen of another equal-sized file.
    in.data="OSCR new\r\n";
    assert(sdLogFindStartCached(in,buffer,uint32_t(in.data.size()),start,cache,scanned));
    assert(start==original(in.data)&&scanned==in.data.size());
    in.data+="OSCR again\r\n"; in.failRead=int(in.calls);
    assert(!sdLogFindStartCached(in,buffer,uint32_t(in.data.size()),start,cache,scanned));
    in.failRead=-1;
    assert(sdLogFindStartCached(in,buffer,uint32_t(in.data.size()),start,cache,scanned));
    assert(start==original(in.data)&&scanned==in.data.size());
    cache=SdLogLastHeader(); in.data=std::string(in.data.size(),'x');
    assert(sdLogFindStartCached(in,buffer,uint32_t(in.data.size()),start,cache,scanned));
    assert(start==original(in.data)&&scanned==in.data.size());
    cases+=4;
  }
  printf("PASS: %u log scan/copy parity and error cases\n",cases);
}
