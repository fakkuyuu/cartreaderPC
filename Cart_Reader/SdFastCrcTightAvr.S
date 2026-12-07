// SPDX-License-Identifier: GPL-3.0-or-later
#include "Config.h"
#include "SdFastCrcTightConfig.h"
#if defined(__AVR_ATmega2560__) && OPTION_SD_ROM_WRITE_FAST && OPTION_SD_FASTCRC_TIGHT
// Only invoked through a dedicated physical SD callback checked at send
// time for SPI master, MSB first, mode 0, F_CPU/2. Every inter-byte path
// has >=18 cycles before STATUS; read SPSR to acknowledge SPIF before
// the next SPDR write. Final transfer still polls and drains SPDR.
// The shared IEEE Flash table is 256-byte aligned, near PROGMEM.
// Cartridge GPIO is exclusively owned by the synchronous dump. No ISR
// may change these latch values, as required by the cartridge bus itself.
    .macro STATUS
    in r0,0x2d
    .endm
    .macro DRAIN
1:  in r0,0x2d
    sbrs r0,7
    rjmp 1b
    in r0,0x2e
    .endm
    .macro CRC_INDEX a
    eor \a,r22
    mul \a,r25
    .endm
    .macro CRC_LOAD a,b,c,d,base,ram=0,lo=r14
    movw r30,r0
    .if \ram
    add r30,\lo
    adc r31,\base
    ld r22,Z+
    eor \b,r22
    ld r22,Z+
    eor \c,r22
    ld r22,Z+
    eor \d,r22
    ld \a,Z
    .else
    add r31,\base
    lpm r22,Z+
    eor \b,r22
    lpm r22,Z+
    eor \c,r22
    lpm r22,Z+
    eor \d,r22
    lpm \a,Z
    .endif
    .endm
    .macro CRC a,b,c,d,base,ram=0,lo=r14
    CRC_INDEX \a
    CRC_LOAD \a,\b,\c,\d,\base,\ram,\lo
    .endm
    .macro START
    ld r22,X+
    out 0x2e,r22
    .endm
    .macro RD_SETUP
    lds r23,0x102
    ori r23,0x40
    mov r2,r23
    andi r23,0xbf
    mov r3,r23
    .endm
    .macro RDLOW
    sts 0x102,r3
    .endm
    .macro RDHIGH
    sts 0x102,r2
    .endm

// GBA: original ABI: source, destination, raw CRC, table. Original
// address latch and data-direction setup are in the caller.
    .macro GBA_FIRST a,b,c,d,ram=0
    START
    RDLOW
    CRC \a,\b,\c,\d,r17,\ram,r16
    lds r23,0x106
    in r22,0x0f
    st Y+,r22
    st Y+,r23
    RDHIGH
    .endm
    .macro GBA_SECOND a,b,c,d,ram=0
    START
    CRC \a,\b,\c,\d,r17,\ram,r16
    .endm
    .macro GBA_RETURN_BODY
    movw r22,r18
    movw r24,r20
    clr r1
    pop r29
    pop r28
    pop r3
    pop r2
    ret
    .endm
    .macro GBA_KERNEL name,ram=0
    .section .text.\name,"ax",@progbits
    .global \name
    .type \name,@function
\name:
    push r2
    push r3
    push r28
    push r29
    movw r26,r24
    movw r28,r22
    RD_SETUP
    ldi r25,4
    ldi r24,128
    rjmp 3f
2:  STATUS
3:
    GBA_FIRST r18,r19,r20,r21,\ram
    STATUS
    GBA_SECOND r19,r20,r21,r18,\ram
    STATUS
    GBA_FIRST r20,r21,r18,r19,\ram
    STATUS
    GBA_SECOND r21,r18,r19,r20,\ram
    dec r24
    breq 4f
    rjmp 2b
4:  DRAIN
#if OPTION_SD_FASTCRC_PHASE37
    jmp sdTightGbaReturn
#else
    GBA_RETURN_BODY
#endif
    .size \name,.-\name
    .endm
 #if defined(ENABLE_GBX) && SD_STANDALONE_GBA_FAST
    GBA_KERNEL gbaSdFastCrcSend512
#if OPTION_SD_FASTCRC_RAM_ALL
    GBA_KERNEL gbaSdFastCrcRamSend512,1
#endif
#endif

// Other four kernels retain the phase 26/28 ABI: src r25:r24, dst
// r23:r22, address r21:r20, CRC r19:r16, table r15:r14, sum* r13:r12.
// r4 is a dedicated zero register, not r1 (MUL clobbers r1).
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
    .macro RETURN_BODY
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
    pop r5
    pop r4
    pop r3
    pop r2
    ret
    .endm
    .macro RETURN name
    DRAIN
#if OPTION_SD_FASTCRC_PHASE37
    jmp sdTightPairReturn
#else
    RETURN_BODY
#endif
    .size \name,.-\name
    .endm
    .macro SUMLOW
    add r10,r22
    adc r11,r4
    .endm

// Aligned 512-byte sector = two 256-byte pages; set high address once
// per page. Initial and next-page setup occurs before the read strobe.
    .macro PAGE_START counted=1
    ldi r24,2
    mov r5,r24
    .if \counted
    ldi r24,64
    .endif
    sts 0x108,r21
    rjmp 3f
2:  STATUS
3:
    .endm
    .macro PAGE_END name,counted=1
    .if \counted
    dec r24
    .endif
    breq 4f
    rjmp 2b
4:  dec r5
    breq 5f
    inc r21
    sts 0x108,r21
    .if \counted
    ldi r24,64
    .endif
    rjmp 2b
5:  RETURN \name
    .endm
    .macro SNES a,b,c,d,ram=0
    START
    out 0x11,r20
    SUMLOW
    CRC \a,\b,\c,\d,r15,\ram,r14
    in r23,0x06
    st Y+,r23
    inc r20
    .endm
    .macro SNES_KERNEL name,ram=0
    BEGIN \name
#if OPTION_SD_FASTCRC_PHASE34
    PAGE_START 0
#else
    PAGE_START
#endif
    SNES r16,r17,r18,r19,\ram
    STATUS
    SNES r17,r18,r19,r16,\ram
    STATUS
    SNES r18,r19,r16,r17,\ram
    STATUS
    SNES r19,r16,r17,r18,\ram
#if OPTION_SD_FASTCRC_PHASE34
    PAGE_END \name,0
#else
    PAGE_END \name
#endif
    .endm
    SNES_KERNEL snesSdFastCrcSend512
#if OPTION_SD_FASTCRC_RAM_ALL
    SNES_KERNEL snesSdFastCrcRamSend512,1
#endif

// GB: replace the four address-settling NOPs with outgoing sum and
// CRC index generation (5 cycles). CRC loads provide the RD-low delay.
    .macro GB a,b,c,d,ram=0
    START
    out 0x11,r20
    SUMLOW
    CRC_INDEX \a
    RDLOW
    CRC_LOAD \a,\b,\c,\d,r15,\ram,r14
    in r23,0x06
    st Y+,r23
    RDHIGH
    inc r20
    .endm
    .macro GB_KERNEL name,ram=0
    BEGIN \name
    RD_SETUP
#if OPTION_SD_FASTCRC_PHASE33
    // Driver arms only 512-byte-aligned addresses; the fourth INC of
    // each group already supplies Z when the 256-byte page wraps.
    PAGE_START 0
#else
    PAGE_START
#endif
    GB r16,r17,r18,r19,\ram
    STATUS
    GB r17,r18,r19,r16,\ram
    STATUS
    GB r18,r19,r16,r17,\ram
    STATUS
    GB r19,r16,r17,r18,\ram
#if OPTION_SD_FASTCRC_PHASE33
    PAGE_END \name,0
#else
    PAGE_END \name
#endif
    .endm
    GB_KERNEL gbSdFastCrcSend512
#if OPTION_SD_FASTCRC_RAM_ALL
    GB_KERNEL gbSdFastCrcRamSend512,1
#endif

// MD: same CE/RD/PJ/PG ordering and one address settle NOP. Cache
// PH/PJ latch values once per sector; upper address ports set by caller.
    .macro MD_CRC a,b,c,d,ram=0
    CRC \a,\b,\c,\d,r15,\ram,r14
    .endm
    .macro MD_FIRST a,b,c,d,ram=0
    START
    out 0x11,r20
#if OPTION_SD_FASTCRC_PHASE33
    // Fill the original one-cycle address settle with the outgoing sum.
    add r11,r22
#else
    nop
#endif
    sts 0x102,r3
    sts 0x102,r5
    sts 0x105,r7
#if OPTION_SD_FASTCRC_PHASE34
    out 0x14,r21
#else
    cbi 0x14,5
#endif
#if !OPTION_SD_FASTCRC_PHASE33
    add r11,r22
#endif
    MD_CRC \a,\b,\c,\d,\ram
    in r23,0x00
    st Y+,r23
    in r23,0x06
    st Y+,r23
    sts 0x102,r6
    sts 0x102,r2
    sts 0x105,r8
#if OPTION_SD_FASTCRC_PHASE34
    out 0x14,r9
#else
    sbi 0x14,5
#endif
#if !OPTION_SD_FASTCRC_PHASE33
    inc r20
#endif
    .endm
    .macro MD_SECOND a,b,c,d,ram=0
    START
    SUMLOW
    MD_CRC \a,\b,\c,\d,\ram
#if OPTION_SD_FASTCRC_PHASE33
    // Aligned sector is exactly one 256-word page. Keep Z from INC
    // until the loop branch after the second word.
    inc r20
#endif
    .endm
    .macro MD_KERNEL name,ram=0
    BEGIN \name
#if OPTION_SD_FASTCRC_PHASE34
    push r9
    // PG5 is the remaining MD read strobe. Preserve all other latch bits.
    in r23,0x14
    ori r23,0x20
    mov r9,r23
    andi r23,0xdf
    mov r21,r23
#endif
    push r6
    push r7
    push r8
    lds r23,0x102
    ori r23,0x48
    mov r2,r23
    andi r23,0xf7
    mov r3,r23
    andi r23,0xbf
    mov r5,r23
    ori r23,0x08
    mov r6,r23
    lds r23,0x105
    ori r23,0x02
    mov r8,r23
    andi r23,0xfd
    mov r7,r23
#if !OPTION_SD_FASTCRC_PHASE33
    ldi r24,128
#endif
    rjmp 3f
2:  STATUS
3:
    MD_FIRST r16,r17,r18,r19,\ram
    STATUS
    MD_SECOND r17,r18,r19,r16,\ram
    STATUS
    MD_FIRST r18,r19,r16,r17,\ram
    STATUS
    MD_SECOND r19,r16,r17,r18,\ram
#if !OPTION_SD_FASTCRC_PHASE33
    dec r24
#endif
    breq 4f
    rjmp 2b
4:  pop r8
    pop r7
    pop r6
#if OPTION_SD_FASTCRC_PHASE34
    pop r9
#endif
    RETURN \name
    .endm
    MD_KERNEL mdSdFastCrcSend512
#if OPTION_MD_SD_RAM_CRC
    MD_KERNEL mdSdFastCrcRamSend512,1
#endif

// N64: existing ALE/latch setup remains in caller. Preserve big-endian
// PINK then PINF read order and the original RD minimum low interval.
    .macro N64_FIRST a,b,c,d,ram=0
    START
    RDLOW
    CRC \a,\b,\c,\d,r15,\ram,r14
    lds r23,0x106
    st Y+,r23
    in r23,0x0f
    st Y+,r23
    RDHIGH
    .endm
    .macro N64_KERNEL name,ram=0
    BEGIN \name
    RD_SETUP
    ldi r24,128
    rjmp 3f
2:  STATUS
3:
    N64_FIRST r16,r17,r18,r19,\ram
    STATUS
    START
    CRC r17,r18,r19,r16,r15,\ram
    STATUS
    N64_FIRST r18,r19,r16,r17,\ram
    STATUS
    START
    CRC r19,r16,r17,r18,r15,\ram
    dec r24
    breq 4f
    rjmp 2b
4:  RETURN \name
    .endm
    N64_KERNEL n64SdFastCrcSend512
#if OPTION_SD_FASTCRC_RAM_ALL
    N64_KERNEL n64SdFastCrcRamSend512,1
#endif

#if OPTION_SD_FASTCRC_PHASE37
// The hot loop, GPIO sequence, and final SPI drain are unchanged. Only
// after the last SPDR read, jump to the identical ABI-specific epilogue.
// Separate sections retain link-time garbage collection of unused code.
    .section .text.sdTightGbaReturn,"ax",@progbits
    .type sdTightGbaReturn,@function
sdTightGbaReturn:
    GBA_RETURN_BODY
    .size sdTightGbaReturn,.-sdTightGbaReturn

    .section .text.sdTightPairReturn,"ax",@progbits
    .type sdTightPairReturn,@function
sdTightPairReturn:
    RETURN_BODY
    .size sdTightPairReturn,.-sdTightPairReturn
#endif
#endif
