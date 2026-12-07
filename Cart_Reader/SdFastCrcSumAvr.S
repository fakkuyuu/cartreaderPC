// SPDX-License-Identifier: GPL-3.0-or-later
#include "Config.h"
#include "SdFastCrcTightConfig.h"
#if defined(__AVR_ATmega2560__) && OPTION_SD_ROM_WRITE_FAST
// Shared CRC32 + unsigned byte sum. The sum is modulo 65536. CRC uses
// the existing near-PROGMEM interleaved IEEE table, no RAM table needed.
    .macro SUM lo,hi,value
    add \lo, \value
    brcc 1f
    inc \hi
1:
    .endm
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
    .macro PLAIN a,b,c,d
    ld r0, X+
    SUM r14,r15,r0
    STEP \a,\b,\c,\d,r0,r18,r19
    .endm
    .section .text.sdFastCrcSumFlash512,"ax",@progbits
    .global sdFastCrcSumFlash512
    .type sdFastCrcSumFlash512, @function
// src r25:r24, raw r23:r20, table r19:r18, sum* r17:r16.
sdFastCrcSumFlash512:
    push r14
    push r15
    clr r14
    clr r15
    movw r26,r24
    ldi r25,4
    ldi r24,128
2:
    PLAIN r20,r21,r22,r23
    PLAIN r21,r22,r23,r20
    PLAIN r22,r23,r20,r21
    PLAIN r23,r20,r21,r22
    dec r24
    breq 3f
    rjmp 2b
3:
    movw r26,r16
    st X+,r14
    st X,r15
    movw r24,r22
    movw r22,r20
    clr r1
    pop r15
    pop r14
    ret
    .size sdFastCrcSumFlash512,.-sdFastCrcSumFlash512

#if !OPTION_SD_FASTCRC_TIGHT
    .macro WAIT
1:  in r0,0x2d
    sbrs r0,7
    rjmp 1b
    .endm
    .macro SEND a,b,c,d
    ld r22,X+
    out 0x2e,r22
    out 0x11,r20
    sts 0x108,r21
    SUM r10,r11,r22
    STEP \a,\b,\c,\d,r22,r14,r15
    // PORTK has been stable throughout the CRC step (>6 cycles).
    in r23,0x06
    st Y+,r23
    subi r20,0xff
    sbci r21,0xff
    .endm
    .section .text.snesSdFastCrcSend512,"ax",@progbits
    .global snesSdFastCrcSend512
    .type snesSdFastCrcSend512, @function
// src r25:r24, dst r23:r22, address r21:r20, raw r19:r16,
// table r15:r14, sum* r13:r12. Bank PORTL is set by caller and unchanged.
// Prefetch within the same bank ONLY. SPI send completes before return.
snesSdFastCrcSend512:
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
    SEND r16,r17,r18,r19
    WAIT
    SEND r17,r18,r19,r16
    WAIT
    SEND r18,r19,r16,r17
    WAIT
    SEND r19,r16,r17,r18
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
    .size snesSdFastCrcSend512,.-snesSdFastCrcSend512
#endif
#endif
