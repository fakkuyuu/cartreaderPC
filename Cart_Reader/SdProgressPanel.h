// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Keep all progress messages and log writes. Only physical panel refresh
// may be deferred; refresh at every fourth step and always at completion.
static inline bool sdProgressPanelDue(uint8_t previous, uint8_t current,
                                      uint8_t steps, bool sparse) {
  return !sparse || current >= steps || (previous >> 2) != (current >> 2);
}
