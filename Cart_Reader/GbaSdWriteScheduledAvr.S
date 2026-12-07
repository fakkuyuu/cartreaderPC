// SPDX-License-Identifier: GPL-3.0-or-later
#include "Config.h"
#if defined(__AVR_ATmega2560__) && OPTION_SD_ROM_WRITE_FAST && defined(ENABLE_GBX) && !SD_STANDALONE_GBA_FAST
    .section .text.gbaSdWriteBurst512AvrScheduled,"ax",@progbits
    .global gbaSdWriteBurst512AvrScheduled
    .type gbaSdWriteBurst512AvrScheduled, @function
// ABI: src r25:r24, dst r23:r22. Caller latches CS low, RD high.
// Keep the existing PORT H RMW, four-cycle RD setup and SPIF checks.
// Move the two SRAM stores to the second SPI byte. Try polling at cycle
// 16; if SPIF is not ready at either early poll, use the 17-cycle schedule
// for the remaining words. No assumption about actual completion latency.
// Return r24=1 if all early polls succeeded, 0 if the slow path was used.
    .macro FIRST
    out 0x2e, r18
    lds r20, 0x102
    andi r20, 0xbf
    sts 0x102, r20
    ld r19, X+
    nop
    nop
    lds r21, 0x106
    in r22, 0x0f
    nop
    nop
    nop
    .endm
    .macro SECOND
    out 0x2e, r19
    lds r20, 0x102
    ori r20, 0x40
    sts 0x102, r20
    st Z+, r22
    st Z+, r21
    .endm
    .macro WAIT_SPIF
1:  in r0, 0x2d
    sbrs r0, 7
    rjmp 1b
    .endm

gbaSdWriteBurst512AvrScheduled:
    movw r26, r24
    movw r30, r22
    ldi r25, 0             // wrap: 256 words
    ld r18, X+
    rjmp .Lfast
.Lfast_wait:
    in r0, 0x2d
    sbrs r0, 7
    rjmp .Lslow_wait
.Lfast:
    FIRST
    in r0, 0x2d
    sbrs r0, 7
    rjmp .Lslow_finish
    SECOND
    dec r25
    breq .Ldone_fast
    ld r18, X+
    rjmp .Lfast_wait
.Ldone_fast:
    ldi r24, 1
    rjmp .Ldrain
.Lslow_wait:
    WAIT_SPIF
    FIRST
    nop
.Lslow_finish:
    WAIT_SPIF
    SECOND
    dec r25
    breq .Ldone_slow
    ld r18, X+
    nop
    rjmp .Lslow_wait
.Ldone_slow:
    ldi r24, 0
.Ldrain:
    WAIT_SPIF
    in r0, 0x2e
    ret
    .size gbaSdWriteBurst512AvrScheduled, .-gbaSdWriteBurst512AvrScheduled
#endif
