// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#define NES_BANK_FLASH PROGMEM
#else
#define NES_BANK_FLASH
#endif

// Phase 47: simple mapper operations only. Mapper ID is the low ten
// bits; the high six select a shared six-byte ROM bank recipe.
// control: shift[3:0], count scale[5:4] (/2, x1, x2, x4), kind[7:6].
// span: end address in KiB[5:0], PRG start=0x2000[6], stride=2[7].
// Register values remain byte-truncated; addresses wrap to 16 bits.
struct NesSimpleBankRecipe {
  uint16_t reg, mask;
  uint8_t control, span;
};
static_assert(sizeof(NesSimpleBankRecipe) == 6, "packed bank recipe");
static const NesSimpleBankRecipe nesSimpleRecipes[] NES_BANK_FLASH = {
  {0xa000,0xffff,0x20,0x08},
  {0xa000,0xffff,0x10,0x10},
  {0xa000,0xffff,0x20,0x50},
  {0x8000,0xffff,0x10,0x10},
  {0x7000,0xffff,0x00,0x20},
  {0x8000,0x0007,0x90,0xa0},
  {0x8000,0xffff,0x04,0x20},
  {0xf000,0xffff,0x10,0x10},
  {0x8000,0xffff,0x14,0x10},
  {0xc000,0xffff,0x10,0x10},
  {0x4100,0xffff,0x03,0x20},
  {0x7efa,0xffff,0x20,0x08},
  {0x7efa,0xffff,0x22,0x08},
  {0x8000,0xffff,0x20,0x08},
  {0x6000,0xffff,0x04,0x20},
  {0xc000,0xffff,0x01,0x20},
  {0x5000,0xffff,0x00,0x20},
  {0x4100,0x0007,0x43,0x20},
  {0x8000,0xffff,0x03,0x20},
  {0x8008,0xffff,0x10,0x10},
  {0x8000,0xffff,0x16,0x10},
  {0x4132,0x000f,0x44,0x20},
  {0x8000,0x0007,0x90,0x10},
  {0x8000,0x00ff,0x80,0x20},
  {0x8000,0x3fff,0x91,0x10},
  {0x8000,0x001f,0x52,0x10},
  {0x8000,0x1fff,0x92,0x10},
  {0x8083,0x000f,0x83,0x20},
  {0x5fff,0x000f,0x44,0x20},
  {0x6000,0xffff,0x10,0x10},
  {0xe001,0xffff,0x10,0x10},
  {0x8000,0x003f,0x90,0xa0},
  {0xffb0,0xffff,0xc4,0x08},
  {0xb000,0xffff,0x30,0x01},
  {0x8002,0xffff,0x20,0x02},
  {0x4200,0xffff,0x00,0x08},
  {0x7000,0xffff,0x02,0x08},
  {0x8000,0x000f,0x50,0x04},
  {0xfc00,0xffff,0x30,0x01},
  {0x8000,0x0007,0x83,0x08},
  {0x8000,0xffff,0x88,0x08},
  {0x8800,0xffff,0x20,0x02},
  {0x8000,0xffff,0x24,0x02},
  {0x8000,0xffff,0x04,0x08},
  {0x4100,0xffff,0x00,0x08},
  {0xc000,0xffff,0x00,0x08},
  {0xa000,0xffff,0x30,0x01},
  {0x6000,0xffff,0x10,0x04},
  {0x6000,0xffff,0x00,0x08},
  {0x8000,0x0007,0x80,0x08},
  {0x8000,0x00ff,0x80,0x08},
  {0x8000,0xffff,0x81,0x08},
  {0x8000,0x0003,0x40,0x08},
  {0x8000,0xffff,0x82,0x08},
  {0x8000,0x000f,0x80,0x08},
  {0x5fff,0x000f,0x40,0x08},
  {0xf000,0x000f,0xc0,0x08},
  {0x8000,0xffff,0xe0,0x02},
  {0x8000,0x0007,0xc0,0x08},
  {0x6000,0xffff,0x04,0x08},
};
static const uint16_t nesSimplePrg[] NES_BANK_FLASH = {
  (uint16_t(0) << 10) | 9,
  (uint16_t(1) << 10) | 10,
  (uint16_t(2) << 10) | 21,
  (uint16_t(3) << 10) | 24,
  (uint16_t(3) << 10) | 26,
  (uint16_t(2) << 10) | 27,
  (uint16_t(3) << 10) | 29,
  (uint16_t(4) << 10) | 38,
  (uint16_t(5) << 10) | 58,
  (uint16_t(6) << 10) | 66,
  (uint16_t(7) << 10) | 68,
  (uint16_t(8) << 10) | 70,
  (uint16_t(9) << 10) | 71,
  (uint16_t(7) << 10) | 73,
  (uint16_t(3) << 10) | 78,
  (uint16_t(10) << 10) | 79,
  (uint16_t(11) << 10) | 80,
  (uint16_t(12) << 10) | 82,
  (uint16_t(13) << 10) | 85,
  (uint16_t(14) << 10) | 86,
  (uint16_t(8) << 10) | 89,
  (uint16_t(15) << 10) | 107,
  (uint16_t(16) << 10) | 111,
  (uint16_t(17) << 10) | 113,
  (uint16_t(13) << 10) | 117,
  (uint16_t(14) << 10) | 140,
  (uint16_t(10) << 10) | 146,
  (uint16_t(18) << 10) | 148,
  (uint16_t(8) << 10) | 152,
  (uint16_t(19) << 10) | 157,
  (uint16_t(20) << 10) | 168,
  (uint16_t(21) << 10) | 189,
  (uint16_t(22) << 10) | 200,
  (uint16_t(23) << 10) | 201,
  (uint16_t(24) << 10) | 202,
  (uint16_t(25) << 10) | 203,
  (uint16_t(11) << 10) | 207,
  (uint16_t(22) << 10) | 212,
  (uint16_t(5) << 10) | 213,
  (uint16_t(26) << 10) | 214,
  (uint16_t(27) << 10) | 227,
  (uint16_t(28) << 10) | 240,
  (uint16_t(29) << 10) | 312,
  (uint16_t(30) << 10) | 399,
  (uint16_t(31) << 10) | 519,
};
static const uint16_t nesSimpleChr[] NES_BANK_FLASH = {
  (uint16_t(32) << 10) | 11,
  (uint16_t(33) << 10) | 32,
  (uint16_t(34) << 10) | 33,
  (uint16_t(35) << 10) | 36,
  (uint16_t(36) << 10) | 38,
  (uint16_t(37) << 10) | 42,
  (uint16_t(34) << 10) | 48,
  (uint16_t(38) << 10) | 56,
  (uint16_t(39) << 10) | 58,
  (uint16_t(40) << 10) | 61,
  (uint16_t(33) << 10) | 65,
  (uint16_t(41) << 10) | 67,
  (uint16_t(42) << 10) | 77,
  (uint16_t(43) << 10) | 78,
  (uint16_t(44) << 10) | 79,
  (uint16_t(45) << 10) | 107,
  (uint16_t(46) << 10) | 117,
  (uint16_t(47) << 10) | 122,
  (uint16_t(48) << 10) | 140,
  (uint16_t(32) << 10) | 144,
  (uint16_t(44) << 10) | 146,
  (uint16_t(47) << 10) | 184,
  (uint16_t(49) << 10) | 200,
  (uint16_t(50) << 10) | 201,
  (uint16_t(51) << 10) | 202,
  (uint16_t(52) << 10) | 203,
  (uint16_t(49) << 10) | 212,
  (uint16_t(39) << 10) | 213,
  (uint16_t(53) << 10) | 214,
  (uint16_t(54) << 10) | 236,
  (uint16_t(55) << 10) | 240,
  (uint16_t(56) << 10) | 261,
  (uint16_t(57) << 10) | 286,
  (uint16_t(58) << 10) | 288,
  (uint16_t(59) << 10) | 319,
};

struct NesSimpleBankJob {
  uint16_t count, reg, mask, start, end;
  uint8_t kind, shift, step;
};
static inline uint16_t nesSimpleFlashWord(const uint16_t* p) {
#ifdef __AVR__
  return pgm_read_word(p);
#else
  return *p;
#endif
}
static inline uint8_t nesSimpleFlashByte(const uint8_t* p) {
#ifdef __AVR__
  return pgm_read_byte(p);
#else
  return *p;
#endif
}

static bool __attribute__((noinline)) nesSimpleBankJob(bool chr, uint16_t mapper,
    int16_t units, NesSimpleBankJob& job) {
  // Reject unsupported IDs before the ten-bit lookup, rather than aliasing.
  if (mapper > 1023) return false;
  const uint16_t* rows = chr ? nesSimpleChr : nesSimplePrg;
  const uint8_t length = chr ? sizeof(nesSimpleChr)/2 : sizeof(nesSimplePrg)/2;
  for (uint8_t i = 0; i < length; ++i) {
    const uint16_t row = nesSimpleFlashWord(rows + i);
    if ((row & 1023U) != mapper) continue;
    const NesSimpleBankRecipe& r = nesSimpleRecipes[row >> 10];
    const uint8_t control = nesSimpleFlashByte(&r.control);
    const uint8_t span = nesSimpleFlashByte(&r.span);
    const uint8_t scale = (control >> 4) & 3;
    job.count = scale ? uint16_t(uint16_t(units) << (scale - 1)) : uint16_t(units / 2);
    job.reg = nesSimpleFlashWord(&r.reg);
    job.mask = nesSimpleFlashWord(&r.mask);
    job.start = span & 64 ? 0x2000 : 0;
    job.end = uint16_t(span & 63) << 10;
    job.kind = control >> 6;
    job.shift = control & 15;
    job.step = span & 128 ? 2 : 1;
    return true;
  }
  return false;
}

// The original PRG address-selection uses addition; CHR address-selection
// uses OR. In the address+value mode only the value is shifted.
static inline void nesSimpleBankWrite(const NesSimpleBankJob& job, bool chr,
    uint16_t i, uint16_t& address, uint8_t& value) {
  const uint16_t masked = i & job.mask;
  address = job.reg;
  if (job.kind == 2) {
    const uint16_t offset = uint16_t(masked << job.shift);
    address = chr ? uint16_t(address | offset) : uint16_t(address + offset);
    value = 0;
  } else if (job.kind == 3) {
    address = uint16_t(address + masked);
    value = uint8_t(i << job.shift);
  } else {
    value = uint8_t(masked << job.shift);
  }
}
#undef NES_BANK_FLASH
