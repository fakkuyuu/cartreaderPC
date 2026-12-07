# AVR comparison

baseline37 → 07-nes-outer

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +28 B  0 → 28  t writeMirroredOuter_NES(unsigned char)
  +26 B  6832 → 6858  t readPRG(bool)
  +18 B  0 → 18  t clearOuter6002_6003_NES()
   -8 B  4006 → 3998  t readCHR(bool)

## Largest increases/decreases in linked symbols
  +28 B  t writeMirroredOuter_NES(unsigned char)
  +26 B  t readPRG(bool)
  +18 B  t clearOuter6002_6003_NES()
   -8 B  t readCHR(bool)

   -8 B  t readCHR(bool)
  +18 B  t clearOuter6002_6003_NES()
  +26 B  t readPRG(bool)
  +28 B  t writeMirroredOuter_NES(unsigned char)

## Target function instruction counts and call sites

Baseline:
readCHR(bool) [1]: 1835 insns, 0 push, 0 pop
readCHR(bool)::__c [1]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [2]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool) [1]: 3069 insns, 0 push, 0 pop
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop

Candidate:
clearOuter6002_6003_NES() [1]: 9 insns, 0 push, 0 pop
readCHR(bool) [1]: 1832 insns, 0 push, 0 pop
  call <writeMirroredOuter_NES(unsigned char)>, nearby register setup: mov r25, r24, mov r24, r17
readCHR(bool)::__c [1]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [2]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool) [1]: 3085 insns, 13 push, 13 pop
  call <writeMirroredOuter_NES(unsigned char)>, nearby register setup: mov r25, r6
  call <clearOuter6002_6003_NES()>, nearby register setup: mov r25, r6
  call <clearOuter6002_6003_NES()>, nearby register setup: ldi r22, 0x00, ldi r24, 0x02, ldi r25, 0x50, ldi r22, 0x00, ldi r24, 0x03, ldi r25, 0x50
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
writeMirroredOuter_NES(unsigned char) [1]: 12 insns, 0 push, 0 pop
