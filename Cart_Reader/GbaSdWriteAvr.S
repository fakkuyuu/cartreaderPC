// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR_ATmega2560__)
    .text
    .global gbaSdWriteBurst512Avr
    .type gbaSdWriteBurst512Avr, @function
// AVR-GCC ABI: src r25:r24, dst r23:r22. C++ latches the aligned ROM
// address before calling and releases CS afterwards. RD initially high.
// X=src, Z=dst, r25=word counter (wraps for 256). Only call-clobbered regs.
// ATmega2560: PINF I/O 0x0f, SPSR 0x2d, SPDR 0x2e;
// PORTH data 0x102, PINK data 0x106. Preserve other PORTH bits at both edges.
gbaSdWriteBurst512Avr:
    movw r26, r24
    movw r30, r22
    clr r25
    ld r18, X+
.Lword:
    out 0x2e, r18
    lds r20, 0x102
    andi r20, 0xbf
    sts 0x102, r20
    ld r19, X+             // two of the four RD-low wait cycles
    nop
    nop
    lds r21, 0x106
    in r22, 0x0f
.Lwait1:
    in r0, 0x2d
    sbrs r0, 7
    rjmp .Lwait1
    in r0, 0x2e
    out 0x2e, r19          // start second byte before RD rising/store
    lds r20, 0x102
    ori r20, 0x40
    sts 0x102, r20
    st Z+, r22             // four RD-high wait cycles (two stores)
    st Z+, r21
    dec r25
    breq .Llast
    ld r18, X+
.Lwait2:
    in r0, 0x2d
    sbrs r0, 7
    rjmp .Lwait2
    in r0, 0x2e
    rjmp .Lword
.Llast:
    in r0, 0x2d
    sbrs r0, 7
    rjmp .Llast
    in r0, 0x2e
    ret
    .size gbaSdWriteBurst512Avr, .-gbaSdWriteBurst512Avr
#endif
