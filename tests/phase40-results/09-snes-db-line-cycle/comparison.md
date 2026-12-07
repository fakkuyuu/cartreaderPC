# AVR comparison

baseline → 09-snes-db-line-cycle

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols

## Largest increases/decreases in linked symbols
  -14 B  t setup_Snes()

  -14 B  t setup_Snes()

## Target function instruction counts and call sites

Baseline:
snesSaveTitleIsUnique(char const*)::__c [1]: 0 insns, 0 push, 0 pop

Candidate:
snesSaveTitleIsUnique(char const*)::__c [1]: 0 insns, 0 push, 0 pop
