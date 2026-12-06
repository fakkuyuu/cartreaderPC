// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR_ATmega2560__)
    .text
    .global sdSpiReceiveCrc512Avr
    .type sdSpiReceiveCrc512Avr, @function

// AVR-GCC ABI: dst r25:r24, seed r23:r20, table r19:r18;
// return raw running CRC r25:r22. Save r16/r17, clear r1 on exit.
// Read exactly 512 bytes into the caller's buffer; while SPI clocks the
// next byte, use the existing interleaved 256 x uint32_t RAM table.
// SPSR=0x2d, SPDR=0x2e, SPIF=7 on ATmega2560. No fixed SCK assumption.
    .macro RX_CRC a,b,c,d,next=1
1:  in r24, 0x2d
    sbrs r24, 7
    rjmp 1b
    in r24, 0x2e
    .if \next
    out 0x2e, r16
    .endif
    st X+, r24
    eor \a, r24
    mul \a, r25
    movw r30, r0
    add r30, r18
    adc r31, r19
    ld r24, Z+
    eor \b, r24
    ld r24, Z+
    eor \c, r24
    ld r24, Z+
    eor \d, r24
    ld \a, Z
    .endm

sdSpiReceiveCrc512Avr:
    push r16
    push r17
    movw r26, r24
    ldi r16, 0xff
    ldi r17, 128
    ldi r25, 4
    out 0x2e, r16
2:
    RX_CRC r20,r21,r22,r23
    RX_CRC r21,r22,r23,r20
    RX_CRC r22,r23,r20,r21
    dec r17
    breq 3f
    RX_CRC r23,r20,r21,r22
    rjmp 2b
3:
    RX_CRC r23,r20,r21,r22,0
    movw r24, r22
    movw r22, r20
    clr r1
    pop r17
    pop r16
    ret
    .size sdSpiReceiveCrc512Avr, .-sdSpiReceiveCrc512Avr
#endif
