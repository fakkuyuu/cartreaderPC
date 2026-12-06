// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdRomWriteScope.h"
#include "SnesSdFastCrc.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

struct Volume {
  bool dedicated=false, enterOk=true, restoreOk=true;
  int enter=0, leave=0;
  bool physicalDedicatedSpi() { return dedicated; }
  bool setPhysicalDedicatedSpi(bool value) {
    if (value) { ++enter; if (!enterOk) return false; }
    else { ++leave; if (!restoreOk) return false; }
    dedicated=value; return true;
  }
};
struct File {
  bool pc=false, open=true, regular=true, closeOk=true;
  uint32_t pos=0,size=0;
  int checkedClose=0, legacyClose=0, allocations=0;
  GbaSdPreallocStatus allocation=GBA_SD_PREALLOC_READY;
  bool isPc() {return pc;}
  bool isOpen(){return open;}
  bool isFile(){return regular;}
  uint32_t curPosition(){return pos;}
  uint32_t fileSize(){return size;}
  GbaSdPreallocStatus preallocatePhysicalRom(uint32_t n){
    ++allocations;
    if(allocation==GBA_SD_PREALLOC_READY) size=n;
    return allocation;
  }
  bool closePhysicalDumpChecked(){++checkedClose;open=false;return closeOk;}
  void close(){++legacyClose;open=false;}
};
int main(){
  unsigned scopes=0,saPlans=0;
  for(int skip=0;skip<7;++skip){
    File f;Volume v;SdRomWriteScope s;
    uint32_t size=1024;
    switch(skip){case 0:f.pc=true;break;case 1:size=0;break;case 2:size=513;break;
      case 3:f.open=false;break;case 4:f.regular=false;break;case 5:f.pos=1;break;case 6:f.size=1;break;}
    assert(s.begin(f,v,size,true)==GBA_SD_PREALLOC_SKIP);
    assert(!s.expected && !v.enter && !f.allocations);
    assert(s.finish(f,v) && f.legacyClose==1 && !f.checkedClose);++scopes;
  }
  for(bool allow:{false,true}) for(bool already:{false,true}) for(bool enterOk:{false,true})
    for(int status=0;status<3;++status){
      File f;Volume v;SdRomWriteScope s;v.dedicated=already;v.enterOk=enterOk;
      f.allocation=static_cast<GbaSdPreallocStatus>(status);
      assert(s.begin(f,v,1024,allow)==f.allocation);
      const bool changed=allow&&!already&&enterOk;
      assert(v.enter==int(allow&&!already)&&f.allocations==1);
      if(status==GBA_SD_PREALLOC_READY){
        assert(s.expected==1024&&s.restoreShared==changed);
        assert(v.dedicated==(already||changed));f.pos=1024;
        assert(s.finish(f,v)&&f.checkedClose==1&&v.dedicated==already);
      }else{
        assert(s.expected==0&&!s.restoreShared&&v.dedicated==already);
        assert(f.checkedClose==int(status==GBA_SD_PREALLOC_FAILED));
        if(status==GBA_SD_PREALLOC_SKIP) assert(s.finish(f,v)&&f.legacyClose==1);
      }
      assert(v.leave==int(changed));++scopes;
    }
  for(int fail=0;fail<4;++fail){
    File f;Volume v;SdRomWriteScope s;
    assert(s.begin(f,v,1024,true)==GBA_SD_PREALLOC_READY);f.pos=1024;
    if(fail==0) f.pos=512;
    if(fail==1) f.size=1536;
    if(fail==2) f.closeOk=false;
    if(fail==3) v.restoreOk=false;
    assert(!s.finish(f,v)&&f.checkedClose==1&&v.leave==1);++scopes;
  }
  for(auto status:{GBA_SD_PREALLOC_SKIP,GBA_SD_PREALLOC_FAILED}){
    File f;Volume v;SdRomWriteScope s;f.allocation=status;v.restoreOk=false;
    assert(s.begin(f,v,1024,true)==GBA_SD_PREALLOC_FAILED);
    assert(f.checkedClose==1&&v.leave==1);++scopes;
  }
  for(int chips:{52,53}) for(uint16_t mb=1;mb<=32;++mb){
    SnesSdFastRomPlan p;
    assert(snesSdFastRomPlan(false,false,false,chips,2*mb,mb,false,p,true));
    assert(p.firstBank==192&&p.endBank==192+2*mb&&p.firstAddress==0&&p.size==uint32_t(mb)*131072UL);
    assert(!snesSdFastRomPlan(false,true,false,chips,2*mb,mb,false,p,true));
    assert(!snesSdFastRomPlan(true,false,false,chips,2*mb,mb,false,p,true));
    assert(!snesSdFastRomPlan(false,false,true,chips,2*mb,mb,false,p,true));
    assert(!snesSdFastRomPlan(false,false,false,chips,2*mb+1,mb,false,p,true));
    ++saPlans;
  }
  SnesSdFastRomPlan p;
  assert(!snesSdFastRomPlan(false,false,false,0,64,32,false,p,true));
  std::printf("PASS: %u write-scope cases, %u SA-1 mapping plans\n",scopes,saPlans);
}
