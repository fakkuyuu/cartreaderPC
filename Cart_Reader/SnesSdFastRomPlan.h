// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

struct SnesSdFastRomPlan {
  uint16_t firstBank, endBank, firstAddress;
  uint32_t size;
};

// Ordinary LoROM/HiROM and linear SA-1 C0-FF ROM. Do not alter other
// mappers, unusual split bank order or Nintendo Power.
// The accepted plan is exactly the existing readLo/HiRomBanks order.
static inline bool snesSdFastRomPlan(bool lo, bool hi, bool np, int chips,
                                     uint16_t banks, uint16_t mbit, bool split,
                                     SnesSdFastRomPlan& plan, bool sa = false) {
  if (sa) {
    if (lo || hi || (chips != 52 && chips != 53)) return false;
    hi = true;
    chips = 0;
  }
  if (lo == hi || np || chips < 0 || chips > 2 || !banks || !mbit ||
      mbit > 32 || (lo && banks == 96 && split)) return false;
  if (banks > (lo ? 128U : 64U)) return false;
  const uint32_t size = uint32_t(banks) * (lo ? 32768UL : 65536UL);
  if (size != uint32_t(mbit) * 131072UL) return false;
  plan.firstBank = lo ? (mbit > 24 ? 128 : 0) : 192;
  plan.endBank = plan.firstBank + banks;
  plan.firstAddress = lo ? 32768U : 0;
  plan.size = size;
  return plan.endBank <= 256;
}

