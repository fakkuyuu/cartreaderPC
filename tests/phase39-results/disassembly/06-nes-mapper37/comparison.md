# AVR comparison

baseline37 → 06-nes-mapper37

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +44 B  0 → 44  t selectMapper37Region_NES(unsigned int, unsigned int)
  -22 B  4006 → 3984  t readCHR(bool)
  -16 B  6832 → 6816  t readPRG(bool)

## Largest increases/decreases in linked symbols
  +44 B  t selectMapper37Region_NES(unsigned int, unsigned int)
  -16 B  t readPRG(bool)
  -22 B  t readCHR(bool)

  -22 B  t readCHR(bool)
  -16 B  t readPRG(bool)
  +44 B  t selectMapper37Region_NES(unsigned int, unsigned int)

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
readCHR(bool) [1]: 1823 insns, 0 push, 0 pop
  call <selectMapper37Region_NES(unsigned int, unsigned int)>, nearby register setup: ldi r25, 0x25, ldi r22, 0x40, ldi r23, 0x00, movw r24, r16
readCHR(bool)::__c [1]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [2]: 0 insns, 0 push, 0 pop
readCHR(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool) [1]: 3060 insns, 0 push, 0 pop
  rcall <selectMapper37Region_NES(unsigned int, unsigned int)>, nearby register setup: ldi r22, 0x08, ldi r23, 0x00, movw r24, r16
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
selectMapper37Region_NES(unsigned int, unsigned int) [1]: 22 insns, 0 push, 0 pop
