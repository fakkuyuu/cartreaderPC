# AVR comparison

baseline37 → 05-nes-conflict

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +102 B  0 → 102  t selectConflictBank_NES(unsigned int, unsigned int, bool)
  -36 B  6832 → 6796  t readPRG(bool)
  +34 B  4006 → 4040  t readCHR(bool)

## Largest increases/decreases in linked symbols
 +102 B  t selectConflictBank_NES(unsigned int, unsigned int, bool)
  +34 B  t readCHR(bool)
   +2 B  t write_reg_byte(unsigned int, unsigned char) [clone .lto_priv]
  -36 B  t readPRG(bool)

  -36 B  t readPRG(bool)
   +2 B  t write_reg_byte(unsigned int, unsigned char) [clone .lto_priv]
  +34 B  t readCHR(bool)
 +102 B  t selectConflictBank_NES(unsigned int, unsigned int, bool)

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
readCHR(bool) [1]: 1856 insns, 11 push, 11 pop
  call <selectConflictBank_NES(unsigned int, unsigned int, bool)>, nearby register setup: movw r22, r16, ldi r24, 0x00, ldi r25, 0x80
readCHR(bool)::__c [1]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [2]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool) [1]: 3049 insns, 0 push, 0 pop
  rcall <selectConflictBank_NES(unsigned int, unsigned int, bool)>, nearby register setup: mov r20, r12, movw r22, r16, ldi r24, 0x00, ldi r25, 0xC0
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
selectConflictBank_NES(unsigned int, unsigned int, bool) [1]: 51 insns, 9 push, 9 pop
