// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdFastCrcTightConfig.h"
#if defined(__AVR_ATmega2560__) && !OPTION_SD_FASTCRC_TIGHT
// ATmega2560, near-PROGMEM IEEE CRC table. One sector per call.
// src r25:r24, dst r23:r22, address r21:r20, raw r19:r16,
// table r15:r14, sum* r13:r12. ABI callee-saved registers preserved.
    .macro WAIT
1:  in r0,0x2d
    sbrs r0,7
    rjmp 1b
    .endm
    .macro STEP a,b,c,d
    eor \a,r22
    mul \a,r25
    movw r30,r0
    add r30,r14
    adc r31,r15
    lpm r22,Z+
    eor \b,r22
    lpm r22,Z+
    eor \c,r22
    lpm r22,Z+
    eor \d,r22
    lpm \a,Z
    .endm
    .macro SUMLOW
    add r10,r22
    brcc 1f
    inc r11
1:
    .endm
    .macro BEGIN name
    .section .text.\name,"ax",@progbits
    .global \name
    .type \name,@function
\name:
    push r10
    push r11
    push r16
    push r17
    push r28
    push r29
    clr r10
    clr r11
    movw r26,r24
    movw r28,r22
    ldi r25,4
    ldi r24,128
    rjmp 3f
2:  WAIT
3:
    .endm
    .macro END name
    dec r24
    breq 4f
    rjmp 2b
4:  WAIT
    in r0,0x2e
    movw r26,r12
    st X+,r10
    st X,r11
    movw r22,r16
    movw r24,r18
    clr r1
    pop r29
    pop r28
    pop r17
    pop r16
    pop r11
    pop r10
    ret
    .size \name,.-\name
    .endm
    .macro START
    ld r22,X+
    out 0x2e,r22
    .endm
    .macro RDLOW
    lds r23,0x102
    andi r23,0xbf
    sts 0x102,r23
    .endm
    .macro RDHIGH
    lds r23,0x102
    ori r23,0x40
    sts 0x102,r23
    .endm

// GB: DDRC input, PORTC pullups set once by the caller. Preserve the
// original >=4-cycle address-to-RD, RD-to-data, and RD-high intervals.
    .macro GB a,b,c,d
    START
    out 0x11,r20
    sts 0x108,r21
    nop
    nop
    nop
    nop
    RDLOW
    SUMLOW
    STEP \a,\b,\c,\d
    in r23,0x06
    st Y+,r23
    RDHIGH
    subi r20,0xff
    sbci r21,0xff
    .endm
    BEGIN gbSdFastCrcSend512
    GB r16,r17,r18,r19
    WAIT
    GB r17,r18,r19,r16
    WAIT
    GB r18,r19,r16,r17
    WAIT
    GB r19,r16,r17,r18
    END gbSdFastCrcSend512

// MD: caller sets PORTL/K for the aligned 256-word next sector;
// only PORTF changes (0..255). Same active-low control order as legacy.
// CRC work replaces the six NOPs with a longer stable read interval.
    .macro MD_FIRST a,b,c,d
    START
    out 0x11,r20
    nop
    lds r23,0x102
    andi r23,0xf7
    sts 0x102,r23
    RDLOW
    lds r23,0x105
    andi r23,0xfd
    sts 0x105,r23
    cbi 0x14,5
    add r11,r22
    STEP \a,\b,\c,\d
    in r23,0x00
    st Y+,r23
    in r23,0x06
    st Y+,r23
    lds r23,0x102
    ori r23,0x08
    sts 0x102,r23
    RDHIGH
    lds r23,0x105
    ori r23,0x02
    sts 0x105,r23
    sbi 0x14,5
    inc r20
    .endm
    .macro MD_SECOND a,b,c,d
    START
    SUMLOW
    STEP \a,\b,\c,\d
    .endm
    BEGIN mdSdFastCrcSend512
    MD_FIRST r16,r17,r18,r19
    WAIT
    MD_SECOND r17,r18,r19,r16
    WAIT
    MD_FIRST r18,r19,r16,r17
    WAIT
    MD_SECOND r19,r16,r17,r18
    END mdSdFastCrcSend512

// N64: caller latches the next 512-byte absolute address, then returns
// PORTF/K to inputs. One RD pulse per word, PINK first, PINF second.
    .macro N64_FIRST a,b,c,d
    START
    RDLOW
    STEP \a,\b,\c,\d
    lds r23,0x106
    st Y+,r23
    in r23,0x0f
    st Y+,r23
    RDHIGH
    .endm
    .macro N64_SECOND a,b,c,d
    START
    STEP \a,\b,\c,\d
    .endm
    BEGIN n64SdFastCrcSend512
    N64_FIRST r16,r17,r18,r19
    WAIT
    N64_SECOND r17,r18,r19,r16
    WAIT
    N64_FIRST r18,r19,r16,r17
    WAIT
    N64_SECOND r19,r16,r17,r18
    END n64SdFastCrcSend512
#endif
