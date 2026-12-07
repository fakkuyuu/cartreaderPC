# AVR comparison

baseline → 03-nes-byte-stride

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +128 B  0 → 128  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]
 -114 B  114 → 0  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]
  -16 B  6806 → 6790  t readPRG(bool)

## Largest increases/decreases in linked symbols
 +128 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]
  -16 B  t readPRG(bool)
 -114 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]

 -114 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]
  -16 B  t readPRG(bool)
 +128 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]

## Target function instruction counts and call sites

Baseline:
dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop] [1]: 55 insns, 0 push, 0 pop
readPRG(bool) [1]: 3061 insns, 0 push, 0 pop
  rcall <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0xFF, ldi r21, 0x00, movw r22, r16
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x01, ldi r20, 0xFF, ldi r21, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0x1F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x80, ldi r18, 0x03, ldi r20, 0x0F, ldi r21, 0x00, ldi r22, 0x83, ldi r23, 0x80
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x06, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x06, ldi r20, 0x1F, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x98, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x84, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x80, ldi r24, 0x08, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop

Candidate:
dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop] [1]: 64 insns, 5 push, 5 pop
readPRG(bool) [1]: 3052 insns, 0 push, 0 pop
  rcall <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: mov r14, r17, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0xFF, ldi r21, 0x00, movw r22, r16
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x01, ldi r20, 0xFF, ldi r21, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0x1F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r17, 0x80, ldi r18, 0x03, ldi r20, 0x0F, ldi r21, 0x00, ldi r22, 0x83, ldi r23, 0x80
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: mov r14, r27, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x06, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r18, 0x06, ldi r20, 0x1F, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x98, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x84, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x80, ldi r24, 0x08, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned char) [clone .constprop]>, nearby register setup: mov r14, r22, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
