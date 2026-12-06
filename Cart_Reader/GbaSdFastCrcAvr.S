// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdFastCrcTightConfig.h"
#if defined(__AVR_ATmega2560__)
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
    .macro WAIT
1:  in r0, 0x2d
    sbrs r0, 7
    rjmp 1b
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

#if !OPTION_SD_FASTCRC_TIGHT
    .section .text.gbaSdFastCrcSend512,"ax",@progbits
    .global gbaSdFastCrcSend512
    .type gbaSdFastCrcSend512, @function
// src r25:r24, dst r23:r22, raw r21:r18, table r17:r16.
// Caller latches the next cartridge address, RD high. SPI is already active.
// Start each byte only after SPIF, CRC the actual outgoing byte, and read
// exactly one next ROM word per pair. No changes to other PORTH bits.
    .macro FIRST a,b,c,d
    ld r22, X+
    out 0x2e, r22
    lds r23, 0x102
    andi r23, 0xbf
    sts 0x102, r23
    STEP \a,\b,\c,\d,r22,r16,r17
    lds r23, 0x106
    in r22, 0x0f
    st Y+, r22
    st Y+, r23
    lds r23, 0x102
    ori r23, 0x40
    sts 0x102, r23
    .endm
    .macro SECOND a,b,c,d
    WAIT
    ld r22, X+
    out 0x2e, r22
    STEP \a,\b,\c,\d,r22,r16,r17
    .endm
gbaSdFastCrcSend512:
    push r28
    push r29
    movw r26, r24
    movw r28, r22
    ldi r25, 4
    ldi r24, 128
    rjmp 3f
2:  WAIT
3:
    FIRST r18,r19,r20,r21
    SECOND r19,r20,r21,r18
    WAIT
    FIRST r20,r21,r18,r19
    SECOND r21,r18,r19,r20
    dec r24
    breq 4f
    rjmp 2b
4:  WAIT
    in r0, 0x2e
    movw r22, r18
    movw r24, r20
    clr r1
    pop r29
    pop r28
    ret
    .size gbaSdFastCrcSend512, .-gbaSdFastCrcSend512
#endif
#endif
