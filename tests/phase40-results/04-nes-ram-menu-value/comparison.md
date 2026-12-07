# AVR comparison

baseline → 04-nes-ram-menu-value

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  -14 B  66 → 52  t printRamSize_NES(int)
   -4 B  4 → 0  t printRamSize_NES(int)::__c

## Largest increases/decreases in linked symbols
   -4 B  t printRamSize_NES(int)::__c
  -14 B  t printRamSize_NES(int)

  -14 B  t printRamSize_NES(int)
   -4 B  t printRamSize_NES(int)::__c

## Target function instruction counts and call sites

Baseline:
printRamSize_NES(int) [1]: 27 insns, 2 push, 2 pop
  rcall <ramDisplaySizeR70_NES(int)>, nearby register setup: ldi r24, 0xF2, ldi r25, 0x2B, movw r24, r28
printRamSize_NES(int)::__c [1]: 0 insns, 0 push, 0 pop
ramDisplaySizeR70_NES(int) [1]: 61 insns, 0 push, 0 pop

Candidate:
printRamSize_NES(int) [1]: 21 insns, 0 push, 0 pop
  rcall <ramDisplaySizeR70_NES(int)>, nearby register setup: ldi r24, 0xF2, ldi r25, 0x2B
ramDisplaySizeR70_NES(int) [1]: 61 insns, 0 push, 0 pop
