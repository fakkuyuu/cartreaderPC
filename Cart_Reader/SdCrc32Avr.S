// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(__AVR__) && defined(__AVR_HAVE_MUL__)
    .text
    .global sdCrc32RamGroups
    .type sdCrc32RamGroups, @function

// AVR-GCC ABI: data r25:r24, groups r23:r22, crc r21:r18,
// table r17:r16 (callee-saved, read only); return r25:r22.
// Each step rotates the logical CRC byte roles rather than shifting data.
// X = input, Z = table address, r22 = scratch, r23 = constant four.
// No stack, no aligned allocation, no IRQ masking. r1 is cleared on exit.
    .macro CRC_STEP a,b,c,d
    ld r22, X+
    eor \a, r22
    mul \a, r23
    movw r30, r0
    add r30, r16
    adc r31, r17
    ld r22, Z+
    eor \b, r22
    ld r22, Z+
    eor \c, r22
    ld r22, Z+
    eor \d, r22
    ld \a, Z
    .endm

sdCrc32RamGroups:
    movw r26, r24
    movw r24, r22
    sbiw r24, 0
    breq 2f
    ldi r23, 4
1:
    CRC_STEP r18,r19,r20,r21
    CRC_STEP r19,r20,r21,r18
    CRC_STEP r20,r21,r18,r19
    CRC_STEP r21,r18,r19,r20
    sbiw r24, 1
    brne 1b
2:
    movw r22, r18
    movw r24, r20
    clr r1
    ret
    .size sdCrc32RamGroups, .-sdCrc32RamGroups
#endif
