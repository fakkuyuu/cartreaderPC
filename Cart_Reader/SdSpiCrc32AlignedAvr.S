// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR_ATmega2560__)
    .section .text.sdSpiReceiveCrc512AlignedAvr,"ax",@progbits
    .global sdSpiReceiveCrc512AlignedAvr
    .type sdSpiReceiveCrc512AlignedAvr, @function
// AVR-GCC ABI: dst r25:r24, seed r23:r20, table r19:r18 (r18=0).
// Exactly 512 bytes. The interleaved 1024-byte table is 256-byte aligned.
// Only the high address byte needs the base added after index * 4.
// Poll SPIF for every byte; store all bytes for normal SdFat semantics.
    .macro RX_ALIGNED a,b,c,d,next=1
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
    add r31, r19
    ld r24, Z+
    eor \b, r24
    ld r24, Z+
    eor \c, r24
    ld r24, Z+
    eor \d, r24
    ld \a, Z
    .endm

sdSpiReceiveCrc512AlignedAvr:
    push r16
    push r17
    movw r26, r24
    ldi r16, 0xff
    ldi r17, 64
    ldi r25, 4
    out 0x2e, r16
2:
    RX_ALIGNED r20,r21,r22,r23
    RX_ALIGNED r21,r22,r23,r20
    RX_ALIGNED r22,r23,r20,r21
    RX_ALIGNED r23,r20,r21,r22
    RX_ALIGNED r20,r21,r22,r23
    RX_ALIGNED r21,r22,r23,r20
    RX_ALIGNED r22,r23,r20,r21
    dec r17
    breq 3f
    RX_ALIGNED r23,r20,r21,r22
    rjmp 2b
3:
    RX_ALIGNED r23,r20,r21,r22,0
    movw r24, r22
    movw r22, r20
    clr r1
    pop r17
    pop r16
    ret
    .size sdSpiReceiveCrc512AlignedAvr, .-sdSpiReceiveCrc512AlignedAvr
#endif
