// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdProgressPanel.h"
#include <cassert>
#include <cstdio>

int main() {
  unsigned cases = 0;
  for (unsigned steps = 1; steps <= 255; ++steps) {
    for (unsigned previous = 0; previous < steps; ++previous) {
      for (unsigned current = previous + 1; current <= steps; ++current) {
        bool boundary = false;
        for (unsigned i = previous + 1; i <= current; ++i)
          if (!(i & 3)) boundary = true;
        assert(sdProgressPanelDue(previous, current, steps, false));
        assert(sdProgressPanelDue(previous, current, steps, true) ==
               (boundary || current == steps));
        ++cases;
      }
    }
  }
  // Compare the gated and ungated state transitions across reset,
  // changed-size, completion, repeated and nonmonotonic calls.
  struct State {
    uint8_t previous = 0;
    uint32_t total = 0, unit = 0, next = 0;
    void update(uint32_t p, uint32_t t) {
      if (!p) previous=0;
      if (!p || total!=t) {
        total=t; unit=t/20; if (!unit) unit=1;
        next=previous ? unit*(previous+1UL) : unit;
      }
      if (!p) return;
      if (p>=t) previous=20;
      else while (previous<20 && p>=next) { ++previous; next+=unit; }
    }
  } legacy, fast;
  uint32_t rng=0x330033;
  for (uint32_t i=0; i<100000; ++i) {
    rng=rng*1664525UL+1013904223UL;
    uint32_t total=(i%29==0)?(rng%1000000):legacy.total;
    uint32_t processed=i%17==0?0:(rng%(total+1));
    if (i%31==0) processed=total;
    legacy.update(processed,total);
    if (sdProgressUpdateDue(processed,total,fast.total,fast.previous,fast.next))
      fast.update(processed,total);
    assert(legacy.previous==fast.previous&&legacy.total==fast.total&&
           legacy.unit==fast.unit&&legacy.next==fast.next);
    ++cases;
  }
  unsigned refreshes = 1; // initial bracket always displayed
  for (unsigned i = 1; i <= 20; ++i)
    refreshes += sdProgressPanelDue(i-1, i, 20, true);
  assert(refreshes == 6);
  std::printf("PASS: %u panel transitions; %u/21 refreshes on 20-step progress\n", cases, refreshes);
}
