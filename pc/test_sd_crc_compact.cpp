// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdCrcCompactTable.h"
#include <cassert>
#include <cstdio>
#include <cstring>

int main(){
  alignas(256) uint8_t arena[4096];
  unsigned cases=0;
  for(unsigned offset=0;offset<256;++offset){
    for(unsigned mode=0;mode<9;++mode){
      memset(arena,0xa5,sizeof(arena));
      uint8_t* active=nullptr;size_t reserved=0;
      unsigned allocs=0,releases=0,copies=0,gaps=0;
      const unsigned padding=(256-offset)&255;
      const int16_t before=mode==1?2047:mode==2?2048:2306;
      void* raw=nullptr;SdCrcAlignmentReport report={};
      auto gap=[&]()->int16_t{
        ++gaps;
        if(active){
          if(mode==3&&allocs==1)return 1023;
          if(mode==6&&allocs==2)return 1023;
          return int16_t(before-reserved-2);
        }
        if(mode==8&&allocs==1)return 2048;
        return before;
      };
      auto alloc=[&](size_t n)->void*{
        assert(!active);++allocs;
        assert(n==1024 || n==1024+padding);
        if((mode==4&&allocs==1)||(mode==5&&allocs==2))return nullptr;
        active=arena+(allocs==2?2048:0)+offset;
        if(mode==7&&allocs==2)active=arena+2048+1; // needs 255 bytes
        reserved=n;return active;
      };
      auto release=[&](void* p){assert(p==active);active=nullptr;reserved=0;++releases;};
      auto copy=[&](uint32_t* p){
        ++copies;auto* b=reinterpret_cast<uint8_t*>(p);
        assert(active&&b>=active&&b+1024<=active+reserved);memset(b,0x5a,1024);
      };
      auto* table=sdCrcTryCompactTable(raw,gap,alloc,release,copy,report);
      const bool second=offset!=0 && mode!=1&&mode!=2&&mode!=3&&mode!=4;
      bool ok=mode!=1&&mode!=3&&mode!=4&&!(second&&(mode==5||mode==6||mode==8));
      // Exactly 2048 before cannot meet 1024 post-gap in this heap model.
      if(mode==2)ok=false;
      assert(bool(table)==ok);
      if(ok){
        assert(raw==active&&copies==1&&report.after>=1024);
        auto* b=reinterpret_cast<uint8_t*>(table);
        bool aligned=offset==0 || (second && !(mode==7&&padding<255));
        assert(report.status==(aligned?4:5));
        assert(sdCrcCanUseAligned(table,true)==aligned);
        for(size_t i=0;i<sizeof(arena);++i)assert(arena[i]==(arena+i>=b&&arena+i<b+1024?0x5a:0xa5));
        release(raw);
      }else{assert(!raw&&!active&&!copies&&report.status>=1&&report.status<=3);}
      ++cases;
    }
  }
  // ROM/222 observation: low byte 111, 2226 B gap; exactly 145 extra B.
  uint8_t* block=arena+111;bool held=false;size_t n=0;unsigned allocs=0;
  void* raw=nullptr;SdCrcAlignmentReport report={};
  auto* table=sdCrcTryCompactTable(raw,[&](){return int16_t(2226-(held?n+2:0));},
      [&](size_t size)->void*{assert(!held);held=true;n=size;++allocs;return block;},
      [&](void* p){assert(p==block);held=false;},
      [&](uint32_t* p){assert(reinterpret_cast<uint8_t*>(p)==arena+256);},report);
  assert(table&&raw==block&&n==1169&&report.before==2226&&report.after==1055&&report.status==4&&allocs==2);
  ++cases;
  printf("PASS: %u compact CRC allocation cases\n",cases);
}
