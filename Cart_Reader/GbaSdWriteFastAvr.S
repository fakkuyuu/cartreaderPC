// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR_ATmega2560__)
    .section .text.gbaSdWriteBurst512AvrFast,"ax",@progbits
    .global gbaSdWriteBurst512AvrFast
    .type gbaSdWriteBurst512AvrFast, @function
// ABI: src r25:r24, dst r23:r22; CS low, RD high on entry.
// Exactly 512 outgoing bytes and 256 prefetched words. On ATmega2560,
// reading SPSR with SPIF set followed by accessing SPDR clears SPIF.
// Intermediate SPDR writes discard the unused MISO byte; final read drains it.
// RD-low minimum stays four cycles before PINK/PINF, RD high is restored
// after sampling. Preserve unrelated PORTH bits, no extra RAM or stack.
    .macro WAIT_SPIF
1:  in r0, 0x2d
    sbrs r0, 7
    rjmp 1b
    .endm
    .macro WORD_BODY
    out 0x2e, r18
    lds r20, 0x102
    andi r20, 0xbf
    sts 0x102, r20
    ld r19, X+
    nop
    nop
    lds r21, 0x106
    in r22, 0x0f
    st Z+, r22
    st Z+, r21
    WAIT_SPIF
    out 0x2e, r19
    lds r20, 0x102
    ori r20, 0x40
    sts 0x102, r20
    .endm

gbaSdWriteBurst512AvrFast:
    movw r26, r24
    movw r30, r22
    ldi r25, 128
    ld r18, X+
    rjmp .Lpair
.Lgroup_wait:
    WAIT_SPIF
.Lpair:
    WORD_BODY
    ld r18, X+
    nop                     // align first poll at 9 clocks for 16/17-clock SPI
    WAIT_SPIF
    WORD_BODY
    dec r25
    breq .Ldone
    ld r18, X+
    nop
    rjmp .Lgroup_wait
.Ldone:
    WAIT_SPIF
    in r0, 0x2e
    ret
    .size gbaSdWriteBurst512AvrFast, .-gbaSdWriteBurst512AvrFast
#endif
