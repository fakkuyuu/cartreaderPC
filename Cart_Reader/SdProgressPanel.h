// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// A reset/changed total must still reach the original state machine.
// Otherwise no work is needed until the next cached threshold or completion.
static inline bool sdProgressUpdateDue(uint32_t processed, uint32_t total,
    uint32_t cachedTotal, uint8_t previous, uint32_t nextThreshold) {
  return !processed || total != cachedTotal ||
      (previous < 20 && (processed >= total || processed >= nextThreshold));
}

// Keep all progress messages and log writes. Only physical panel refresh
// may be deferred; refresh at every fourth step and always at completion.
static inline bool sdProgressPanelDue(uint8_t previous, uint8_t current,
                                      uint8_t steps, bool sparse) {
  return !sparse || current >= steps || (previous >> 2) != (current >> 2);
}

// Short physical PCE/WS dumps: still emit every console/log mark, but
// refresh the panel only at the midpoint and completion. The initial
// draw is handled separately by draw_progressbar(0, total).
static inline bool sdProgressShortPanelDue(uint8_t previous, uint8_t current,
                                           uint8_t steps, bool sparse) {
  return !sparse || current >= steps ||
         (previous < steps / 2 && current >= steps / 2);
}

// The output folder is already visible before opening a short PCE ROM.
// The midpoint is still refreshed; the final bracket is drawn in the
// framebuffer and becomes visible with the immediately following CRC UI.
// Never suppress either edge for other cores, PC, or the full panel mode.
static inline bool sdProgressDeferShortPceEdge(uint32_t processed,
    uint32_t total, bool physicalPceRom, bool sparse) {
  return physicalPceRom && sparse && total && total <= 524288UL &&
         (!processed || processed >= total);
}
