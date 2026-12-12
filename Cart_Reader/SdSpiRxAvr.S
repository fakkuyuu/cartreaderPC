// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR_ATmega2560__)
    .text
    .global sdSpiReceive512Avr
    .type sdSpiReceive512Avr, @function

// Mega2560 I/O addresses: SPSR=0x2d, SPDR=0x2e, SPIF=7.
// AVR-GCC ABI: destination r25:r24, X post-increment, r18-r20 scratch.
// Exactly 512 transfers, all clocked with 0xff. Keep SPIF polling: safe
// with slower SCK and interrupt delays, without disabling interrupts.
    .macro WAIT_SPI
1:  in r19, 0x2d
    sbrs r19, 7
    rjmp 1b
    .endm
    .macro RECEIVE_NEXT pad=2
    WAIT_SPI
    in r19, 0x2e
    out 0x2e, r18
    st X+, r19
    .rept \pad
    nop
    .endr
    .endm

sdSpiReceive512Avr:
    movw r26, r24
    ldi r18, 0xff
    ldi r20, 64
    out 0x2e, r18
2:
    .rept 6
    RECEIVE_NEXT
    .endr
    RECEIVE_NEXT 0
    dec r20
    breq 3f
    RECEIVE_NEXT 0
    rjmp 2b
3:
    WAIT_SPI
    in r19, 0x2e
    st X+, r19
    ret
    .size sdSpiReceive512Avr, .-sdSpiReceive512Avr
#endif
