// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "SdFastCrc.h"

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

// Same modulo-65536 internal checksum as calc_checksum for the eligible
// layouts. The 10/12/20/24 Mbit tail is counted as many times as legacy
// mirroring requires. The CRC always covers the actual file bytes once.
struct SnesSdFastCrcState : SdFastCrcState {
  uint32_t total, mirrorStart;
  uint16_t baseSum, mirrorSum;
  uint8_t mirrorCount;
  void begin(uint32_t size) {
    reset(); total = mirrorStart = size;
    baseSum = mirrorSum = 0; mirrorCount = 1;
    switch (size / 131072UL) {
      case 10: case 12: mirrorStart = 1048576UL; break;
      case 20: case 24: mirrorStart = 2097152UL; break;
      default: break;
    }
    if (mirrorStart < total)
      mirrorCount = uint8_t(mirrorStart / (total - mirrorStart));
  }
  template<class File, class Update>
  bool writeSector(File& file, const uint8_t* data, Update update) {
    if (!canAccept512(bytes, total) || file.write(data, 512) != 512) return false;
    // The physical file API does not mutate the source. Do not commit
    // either checksum after a short write, and never include mirror bytes
    // in the file CRC. All eligible mirror boundaries are sector aligned.
    uint16_t sum = 0;
    for (uint16_t i = 0; i < 512; ++i) sum += data[i];
    acceptSector(update(data, raw), sum);
    return true;
  }
  void acceptSector(uint32_t nextRaw, uint16_t sum) {
    if (bytes < mirrorStart) baseSum += sum;
    else mirrorSum += sum;
    accept(nextRaw);
  }
  uint16_t checksum() const {
    return uint16_t(uint32_t(baseSum) + uint32_t(mirrorSum) * mirrorCount);
  }
};
