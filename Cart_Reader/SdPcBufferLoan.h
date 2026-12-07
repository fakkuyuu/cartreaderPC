// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// The PC request buffer is 16 header bytes + 512 payload bytes. The
// synchronous physical MD ROM loop may borrow only the payload while
// PC file RPC and menu input are excluded.
struct SdPcBufferLoan {
  static constexpr uint16_t capacity = 528;
  static constexpr uint8_t prefix = 16;
  bool active = false;
  uint8_t* acquire(uint8_t* control, bool connected, bool pcStorage,
                   bool pcPrefetch, int16_t gap) {
    if (active || !control || !connected || pcStorage || pcPrefetch || gap < 2306)
      return nullptr;
    active = true;
    return control + prefix;
  }
  bool release(uint8_t* control, const uint8_t* buffer) {
    if (!active || !control || buffer != control + prefix) return false;
    active = false;
    return true;
  }
};
