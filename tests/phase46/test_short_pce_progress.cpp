// SPDX-License-Identifier: GPL-3.0-or-later
#include "../../Cart_Reader/SdProgressPanel.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
  const uint32_t totals[] = {0,16384,262144,393216,524288,524289,1048576,2621440};
  unsigned checks = 0;
  for (uint32_t total : totals) {
    for (bool physical : {false,true}) {
      for (bool sparse : {false,true}) {
        const uint32_t points[] = {0,1,total/2,total ? total-1 : 0,total,total+1};
        for (uint32_t p : points) {
          const bool expected = physical && sparse && total>0 && total<=524288 && (p==0 || p>=total);
          assert(sdProgressDeferShortPceEdge(p,total,physical,sparse)==expected);
          ++checks;
        }
      }
    }
  }
  // A short ROM still displays its midpoint. The caller retains every
  // console/log character, and the next CRC render displays the final bar.
  unsigned physicalDraws = 0;
  const uint32_t total = 262144;
  for (uint8_t step=0;step<=20;++step) {
    const uint32_t processed=step==20 ? total : total*step/20;
    const bool refresh = !step || sdProgressShortPanelDue(step-1,step,20,true);
    if (refresh && !sdProgressDeferShortPceEdge(processed,total,true,true)) ++physicalDraws;
  }
  assert(physicalDraws==1);
  std::printf("PCE panel edge policy: %u checks; midpoint retained\n", checks);
}
