// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdFastCrcTightConfig.h"
#if defined(__AVR_ATmega2560__) && OPTION_SD_FASTCRC_TIGHT && OPTION_PCE_WS_SD_AVR
// Aligned 512-byte ROM sectors. The caller owns the cartridge GPIO and
// sets PORTL before the callback; no mapper state is changed here.
// ABI: src r25:r24, dst r23:r22, low address r21:r20, raw CRC r19:r16,
// table r15:r14, reverse table (PCE) or uint16_t* sum (WS) r13:r12.
// CRC Flash table is 256-byte aligned. RAM table can be unaligned.
    .macro BEGIN name
    .section .text.\name,"ax",@progbits
    .global \name
    .type \name,@function
\name:
    push r2
    push r3
    push r4
    push r5
    push r10
    push r11
    push r16
    push r17
    push r28
    push r29
    clr r4
    clr r10
    clr r11
    movw r26,r24
    movw r28,r22
    ldi r25,4
    .endm
    .macro WAIT
1:  in r0,0x2d
    sbrs r0,7
    rjmp 1b
    .endm
    // Same guarded F_CPU/2 SPI schedule as SdFastCrcTightAvr.S.
    // Every path to STATUS has >= 18 CPU cycles since the last SPDR
    // write, including the shortest RAM CRC32 WS second-byte path.
    // Reading SPSR acknowledges SPIF; the last byte still polls/drains.
    .macro STATUS
#if OPTION_PCE_WS_SD_PHASE46
    in r0,0x2d
#else
    WAIT
#endif
    .endm
    .macro START
    ld r22,X+
    out 0x2e,r22
    .endm
    .macro CRC a,b,c,d,ram
    eor \a,r22
    mul \a,r25
    movw r30,r0
    .if \ram
    add r30,r14
    adc r31,r15
    ld r22,Z+
    eor \b,r22
    ld r22,Z+
    eor \c,r22
    ld r22,Z+
    eor \d,r22
    ld \a,Z
    .else
    add r31,r15
    lpm r22,Z+
    eor \b,r22
    lpm r22,Z+
    eor \c,r22
    lpm r22,Z+
    eor \d,r22
    lpm \a,Z
    .endif
    .endm
    .macro SUM
    add r10,r22
    adc r11,r4
    .endm
    .macro PAGE_START
    ldi r24,2
    mov r5,r24
    sts 0x108,r21
    rjmp 3f
2:  STATUS
3:
    .endm
    .macro FINISH name,ws=0
    // The last low-address increment supplies Z at the page boundary.
    breq 4f
    rjmp 2b
4:  dec r5
    breq 5f
    inc r21
    sts 0x108,r21
    rjmp 2b
5:  WAIT
    in r0,0x2e
    .if \ws
    movw r26,r12
    st X+,r10
    st X,r11
    .endif
    movw r22,r16
    movw r24,r18
    clr r1
    pop r29
    pop r28
    pop r17
    pop r16
    pop r11
    pop r10
    pop r5
    pop r4
    pop r3
    pop r2
    ret
    .size \name,.-\name
    .endm

// PCE: after updating the low address, the RAM CRC sequence consumes
// 17 cycles (Flash is longer) before PINC is sampled. This replaces the
// legacy 16 NOPs without shortening the minimum address-settle interval.
// The optional bit reversal is a near-PROGMEM lookup of the incoming byte.
    .macro PCE a,b,c,d,ram,swap
    START
    out 0x11,r20
    CRC \a,\b,\c,\d,\ram
    in r23,0x06
    .if \swap
    movw r30,r12
    add r30,r23
    adc r31,r4
    lpm r23,Z
    .endif
    st Y+,r23
    inc r20
    .endm
    .macro PCE_KERNEL name,ram=0,swap=0
    BEGIN \name
    PAGE_START
    PCE r16,r17,r18,r19,\ram,\swap
    STATUS
    PCE r17,r18,r19,r16,\ram,\swap
    STATUS
    PCE r18,r19,r16,r17,\ram,\swap
    STATUS
    PCE r19,r16,r17,r18,\ram,\swap
    FINISH \name
    .endm
    PCE_KERNEL pceRawSdFastCrcSend512,0,0
    PCE_KERNEL pceSwapSdFastCrcSend512,0,1
#if OPTION_SD_FASTCRC_RAM_ALL
    PCE_KERNEL pceRawSdFastCrcRamSend512,1,0
    PCE_KERNEL pceSwapSdFastCrcRamSend512,1,1
#endif

// WS: assert CART/OE together as in readWord_WS. CRC/sum work provides
// more than the original three NOPs before reading PINA then PINC.
// Store the low byte first, restore both strobes, advance two addresses.
    .macro WS_FIRST a,b,c,d,ram
    START
    out 0x11,r20
    sts 0x102,r3
    SUM
    CRC \a,\b,\c,\d,\ram
    in r23,0x00
    in r22,0x06
    sts 0x102,r2
    st Y+,r22
    st Y+,r23
    .endm
    .macro WS_SECOND a,b,c,d,ram
    START
    SUM
    CRC \a,\b,\c,\d,\ram
#if OPTION_PCE_WS_SD_PHASE46
    // Low byte wraps at each page; SUBI has the required Z result.
    subi r20,0xfe
#else
    inc r20
    inc r20
#endif
    .endm
    .macro WS_KERNEL name,ram=0
    BEGIN \name
    lds r23,0x102
    ori r23,0x48
    mov r2,r23
    andi r23,0xb7
    mov r3,r23
    PAGE_START
    WS_FIRST r16,r17,r18,r19,\ram
    STATUS
    WS_SECOND r17,r18,r19,r16,\ram
    STATUS
    WS_FIRST r18,r19,r16,r17,\ram
    STATUS
    WS_SECOND r19,r16,r17,r18,\ram
    FINISH \name,1
    .endm
    WS_KERNEL wsSdFastCrcSend512
#if OPTION_SD_FASTCRC_RAM_ALL
    WS_KERNEL wsSdFastCrcRamSend512,1
#endif
#endif
