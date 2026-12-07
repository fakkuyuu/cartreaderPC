// SPDX-License-Identifier: GPL-3.0-or-later
#include "Config.h"
#if defined(__AVR_ATmega2560__) && ((defined(ENABLE_GBX) && (SD_STANDALONE_GBA_FAST || SD_STANDALONE_OTHER_FAST)) || (defined(ENABLE_SNES) && SD_STANDALONE_SNES_FAST) || (defined(ENABLE_MD) && SD_STANDALONE_OTHER_FAST) || (defined(ENABLE_SMS) && SD_STANDALONE_OTHER_FAST) || (defined(ENABLE_N64) && OPTION_SD_ROM_WRITE_FAST && defined(OPTION_N64_FASTCRC)))
// Reuse the existing near-PROGMEM interleaved IEEE CRC32 table.
// Raw CRC register roles rotate each byte; no extra RAM table is needed.
    .macro STEP a,b,c,d,scratch,baseLo,baseHi
    eor \a, \scratch
    mul \a, r25
    movw r30, r0
    add r30, \baseLo
    adc r31, \baseHi
    lpm \scratch, Z+
    eor \b, \scratch
    lpm \scratch, Z+
    eor \c, \scratch
    lpm \scratch, Z+
    eor \d, \scratch
    lpm \a, Z
    .endm
    .section .text.gbaSdFastCrcFlash512,"ax",@progbits
    .global gbaSdFastCrcFlash512
    .type gbaSdFastCrcFlash512, @function
// src r25:r24, raw r23:r20, table r19:r18, return r25:r22.
gbaSdFastCrcFlash512:
    movw r26, r24
    ldi r25, 4
    ldi r24, 128
2:
    ld r0, X+
    STEP r20,r21,r22,r23,r0,r18,r19
    ld r0, X+
    STEP r21,r22,r23,r20,r0,r18,r19
    ld r0, X+
    STEP r22,r23,r20,r21,r0,r18,r19
    ld r0, X+
    STEP r23,r20,r21,r22,r0,r18,r19
    dec r24
    brne 2b
    movw r24, r22
    movw r22, r20
    clr r1
    ret
    .size gbaSdFastCrcFlash512, .-gbaSdFastCrcFlash512
#endif
