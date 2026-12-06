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
  unsigned refreshes = 1; // initial bracket always displayed
  for (unsigned i = 1; i <= 20; ++i)
    refreshes += sdProgressPanelDue(i-1, i, 20, true);
  assert(refreshes == 6);
  std::printf("PASS: %u panel transitions; %u/21 refreshes on 20-step progress\n", cases, refreshes);
}
