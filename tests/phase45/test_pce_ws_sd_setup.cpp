// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/PceSdReadState.h"
#include "../../Cart_Reader/SdProgressPanel.h"
#include <cassert>
#include <cstdio>

static bool reusable(bool normal, bool forced, uint32_t kib, const uint8_t* r) {
  return pceCanReuseSdReadState(normal, forced, kib,
      r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7]);
}
int main() {
  uint8_t ready[] = {255,255,0x1f,0x29,0,0x00,0x31,255};
  const uint16_t sizes[] = {16,32,128,256,384,512,768,1024};
  const uint16_t excluded[] = {0,64,2048,2560,4096};
  for (auto size : sizes) {
    assert(reusable(true,false,size,ready));
    assert(!reusable(false,false,size,ready));
    assert(!reusable(true,true,size,ready));
  }
  for (auto size : excluded) assert(!reusable(true,false,size,ready));
  // Flip each individual register bit. Only address, direction and
  // control bits owned by PCE may influence the reuse decision.
  const uint8_t relevant[] = {255,255,0x1f,0x39,255,0x10,0x39,255};
  unsigned pinChecks = 0;
  for (unsigned reg=0;reg<sizeof(ready);++reg) {
    for (unsigned bit=0;bit<8;++bit) {
      ready[reg] ^= uint8_t(1U<<bit);
      assert(reusable(true,false,256,ready) == !(relevant[reg] & (1U<<bit)));
      ready[reg] ^= uint8_t(1U<<bit);
      ++pinChecks;
    }
  }
  // Every legal progress jump; the short panel must show the midpoint
  // once, and always the final mark even if a bank skips thresholds.
  unsigned progressChecks=0;
  for (unsigned prev=0;prev<20;++prev) {
    for (unsigned cur=prev+1;cur<=20;++cur) {
      assert(sdProgressShortPanelDue(prev,cur,20,false));
      assert(sdProgressShortPanelDue(prev,cur,20,true) ==
             (cur==20 || (prev<10 && cur>=10)));
      assert(sdProgressPanelDue(prev,cur,20,true) ==
             (cur==20 || (prev/4 != cur/4)));
      ++progressChecks;
    }
  }
  std::printf("PCE bus guard: %u register-bit checks; progress: %u jumps passed\n",
      pinChecks,progressChecks);
}
