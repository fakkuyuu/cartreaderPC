// SPDX-License-Identifier: GPL-3.0-or-later
// Extracted simple mapper branches from phase 46. Only formatting changed.
static bool legacyPrg(uint16_t mapper, int16_t prgBanks16K, uint16_t base) {
  switch(mapper) {
    case 9: dumpSequentialPRGBanks(prgBanks16K * 2, 0xA000, 0, 0x2000, base); break;
    case 10: dumpSequentialPRGBanks(prgBanks16K, 0xA000, 0, 0x4000, base); break;
    case 21: case 27: dumpSequentialPRGBanks(prgBanks16K * 2, 0xA000, 0, 0x4000, base, 0x2000); break;
    case 24: case 26: case 29: case 78: dumpSequentialPRGBanks(prgBanks16K, 0x8000, 0, 0x4000, base); break;
    case 38: dumpSequentialPRGBanks(prgBanks16K / 2, 0x7000, 0, 0x8000, base); break;
    case 58: case 213: dumpAddrZeroPrg_NES(prgBanks16K, 0x8000, 0x07, 0, 0x8000, base, 2); break;
    case 66: dumpSequentialPRGBanks(prgBanks16K / 2, 0x8000, 4, 0x8000, base); break;
    case 68: case 73: dumpSequentialPRGBanks(prgBanks16K, 0xF000, 0, 0x4000, base); break;
    case 70: case 89: case 152: dumpSequentialPRGBanks(prgBanks16K, 0x8000, 4, 0x4000, base); break;
    case 71: dumpSequentialPRGBanks(prgBanks16K, 0xC000, 0, 0x4000, base); break;
    case 79: case 146: dumpSequentialPRGBanks(prgBanks16K / 2, 0x4100, 3, 0x8000, base); break;
    case 80: case 207: dumpSequentialPRGBanks(prgBanks16K * 2, 0x7EFA, 0, 0x2000, base); break;
    case 82: dumpSequentialPRGBanks(prgBanks16K * 2, 0x7EFA, 2, 0x2000, base); break;
    case 85: case 117: dumpSequentialPRGBanks(prgBanks16K * 2, 0x8000, 0, 0x2000, base); break;
    case 86: case 140: dumpSequentialPRGBanks(prgBanks16K / 2, 0x6000, 4, 0x8000, base); break;
    case 107: dumpSequentialPRGBanks(prgBanks16K / 2, 0xC000, 1, 0x8000, base); break;
    case 111: dumpSequentialPRGBanks(prgBanks16K / 2, 0x5000, 0, 0x8000, base); break;
    case 113: dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x4100, 0x07, 3, 1, 0x8000, base); break;
    case 148: dumpSequentialPRGBanks(prgBanks16K / 2, 0x8000, 3, 0x8000, base); break;
    case 157: dumpSequentialPRGBanks(prgBanks16K, 0x8008, 0, 0x4000, base); break;
    case 168: dumpSequentialPRGBanks(prgBanks16K, 0x8000, 6, 0x4000, base); break;
    case 189: dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x4132, 0x0F, 4, 1, 0x8000, base); break;
    case 200: case 212: dumpAddrZeroPrg_NES(prgBanks16K, 0x8000, 7, 0, 0x4000, base); break;
    case 201: dumpAddrZeroPrg_NES(prgBanks16K / 2, 0x8000, 0xFF, 0, 0x8000, base); break;
    case 202: dumpAddrZeroPrg_NES(prgBanks16K, 0x8000, 0x3FFF, 1, 0x4000, base); break;
    case 203: dumpMaskedPrgR67_NES(prgBanks16K, 0x8000, 0x1F, 2, 1, 0x4000, base); break;
    case 214: dumpAddrZeroPrg_NES(prgBanks16K, 0x8000, 0x1FFF, 2, 0x4000, base); break;
    case 227: dumpAddrZeroPrg_NES(prgBanks16K / 2, 0x8083, 15, 3, 0x8000, base); break;
    case 240: dumpMaskedPrgR67_NES(prgBanks16K / 2, 0x5FFF, 0x0F, 4, 1, 0x8000, base); break;
    case 312: dumpSequentialPRGBanks(prgBanks16K, 0x6000, 0, 0x4000, base); break;
    case 399: dumpSequentialPRGBanks(prgBanks16K, 0xE001, 0, 0x4000, base); break;
    case 519: dumpAddrZeroPrg_NES(prgBanks16K, 0x8000, 0x3F, 0, 0x8000, base, 2); break;
    default: return false;
  }
  return true;
}
static bool legacyChr(uint16_t mapper, int16_t chrBanks4K) {
  switch(mapper) {
    case 11: case 144: dumpAddrValueChrR68_NES(chrBanks4K / 2, 0xFFB0, 0xFFFF, 4, 0x2000); break;
    case 32: case 65: dumpSequentialCHRBanks(chrBanks4K * 4, 0xB000, 0, 0x400); break;
    case 33: case 48: dumpSequentialCHRBanks(chrBanks4K * 2, 0x8002, 0, 0x800); break;
    case 36: dumpSequentialCHRBanks(chrBanks4K / 2, 0x4200, 0, 0x2000); break;
    case 38: dumpSequentialCHRBanks(chrBanks4K / 2, 0x7000, 2, 0x2000); break;
    case 42: dumpMaskedChrR65_NES(chrBanks4K, 0x8000, 0x0F, 0x1000); break;
    case 56: dumpSequentialCHRBanks(chrBanks4K * 4, 0xFC00, 0, 0x400); break;
    case 58: case 213: dumpAddrChrR66_NES(chrBanks4K / 2, 0x07, 3); break;
    case 61: dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 8); break;
    case 67: dumpSequentialCHRBanks(chrBanks4K * 2, 0x8800, 0, 0x800); break;
    case 77: dumpSequentialCHRBanks(chrBanks4K * 2, 0x8000, 4, 0x800); break;
    case 78: dumpSequentialCHRBanks(chrBanks4K / 2, 0x8000, 4, 0x2000); break;
    case 79: case 146: dumpSequentialCHRBanks(chrBanks4K / 2, 0x4100, 0, 0x2000); break;
    case 107: dumpSequentialCHRBanks(chrBanks4K / 2, 0xC000, 0, 0x2000); break;
    case 117: dumpSequentialCHRBanks(chrBanks4K * 4, 0xA000, 0, 0x400); break;
    case 122: case 184: dumpSequentialCHRBanks(chrBanks4K, 0x6000, 0, 0x1000); break;
    case 140: dumpSequentialCHRBanks(chrBanks4K / 2, 0x6000, 0, 0x2000); break;
    case 200: case 212: dumpAddrChrR66_NES(chrBanks4K / 2, 0x07, 0); break;
    case 201: dumpAddrChrR66_NES(chrBanks4K / 2, 0xFF, 0); break;
    case 202: dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 1); break;
    case 203: dumpMaskedChrR65_NES(chrBanks4K / 2, 0x8000, 0x03, 0x2000); break;
    case 214: dumpAddrChrR66_NES(chrBanks4K / 2, 0xFFFF, 2); break;
    case 236: dumpAddrChrR66_NES(chrBanks4K / 2, 0x0F, 0); break;
    case 240: dumpMaskedChrR65_NES(chrBanks4K / 2, 0x5FFF, 0xF, 0x2000); break;
    case 261: dumpAddrValueChrR68_NES(chrBanks4K / 2, 0xF000, 0x0F, 0, 0x2000); break;
    case 286: dumpAddrValueChrR68_NES(chrBanks4K * 2, 0x8000, 0xFFFF, 0, 0x800); break;
    case 288: dumpAddrValueChrR68_NES(chrBanks4K / 2, 0x8000, 0x07, 0, 0x2000); break;
    case 319: dumpSequentialCHRBanks(chrBanks4K / 2, 0x6000, 4, 0x2000); break;
    default: return false;
  }
  return true;
}
