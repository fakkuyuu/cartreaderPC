# AVR comparison

baseline37 → 08-nes-masked

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +132 B  0 → 132  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)
  -94 B  94 → 0  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]
  +12 B  6832 → 6844  t readPRG(bool)

## Largest increases/decreases in linked symbols
 +132 B  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)
  +12 B  t readPRG(bool)
  -94 B  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]

  -94 B  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]
  +12 B  t readPRG(bool)
 +132 B  t dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)

## Target function instruction counts and call sites

Baseline:
dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop] [1]: 45 insns, 0 push, 0 pop
readPRG(bool) [1]: 3069 insns, 0 push, 0 pop
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x03, ldi r20, 0x07, ldi r22, 0x00, ldi r23, 0x41
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x04, ldi r20, 0x0F, ldi r22, 0x32, ldi r23, 0x41
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0x1F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x04, ldi r20, 0x0F, ldi r22, 0xFF, ldi r23, 0x5F
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop

Candidate:
dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int) [1]: 66 insns, 10 push, 9 pop
readPRG(bool) [1]: 3074 insns, 0 push, 0 pop
  rcall <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: ldi r31, 0x80, mov r13, r31, movw r14, r12, ldi r16, 0x02, ldi r18, 0x00, ldi r20, 0xFF, movw r22, r12, movw r24, r10
  rcall <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: mov r15, r21, ldi r16, 0x01, ldi r18, 0x00, ldi r20, 0x0F, ldi r22, 0x00, ldi r23, 0xE0, movw r24, r10
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: movw r14, r12, ldi r16, 0x01, ldi r18, 0x03, ldi r20, 0x07, ldi r22, 0x00, ldi r23, 0x41
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: movw r14, r12, ldi r16, 0x01, ldi r18, 0x04, ldi r20, 0x0F, ldi r22, 0x32, ldi r23, 0x41
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: mov r13, r21, movw r14, r12, ldi r16, 0x01, ldi r18, 0x02, ldi r20, 0x1F, movw r22, r12, movw r24, r10
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: ldi r16, 0x80, mov r13, r16, movw r14, r12, ldi r16, 0x02, ldi r18, 0x00, ldi r20, 0x1F, movw r22, r12, movw r24, r10
  call <dumpMaskedPrgR67_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned char, unsigned int, unsigned int)>, nearby register setup: movw r14, r12, ldi r16, 0x01, ldi r18, 0x04, ldi r20, 0x0F, ldi r22, 0xFF, ldi r23, 0x5F
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
