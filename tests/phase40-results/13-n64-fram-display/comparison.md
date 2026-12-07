# AVR comparison

baseline → 13-n64-fram-display

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +10 B  202 → 212  t getFramType()

## Largest increases/decreases in linked symbols
  +10 B  t getFramType()

  +10 B  t getFramType()

## Target function instruction counts and call sites

Baseline:
getFramType() [1]: 82 insns, 2 push, 2 pop
getFramType()::__c [1]: 0 insns, 0 push, 0 pop
getFramType()::__c [2]: 0 insns, 0 push, 0 pop
getFramType()::__c [3]: 0 insns, 0 push, 0 pop
getFramType()::__c [4]: 0 insns, 0 push, 0 pop
getFramType()::__c [5]: 0 insns, 0 push, 0 pop
getFramType()::__c [6]: 0 insns, 0 push, 0 pop
getFramType()::__c [7]: 0 insns, 0 push, 0 pop

Candidate:
getFramType() [1]: 87 insns, 2 push, 2 pop
getFramType()::__c [1]: 0 insns, 0 push, 0 pop
getFramType()::__c [2]: 0 insns, 0 push, 0 pop
getFramType()::__c [3]: 0 insns, 0 push, 0 pop
getFramType()::__c [4]: 0 insns, 0 push, 0 pop
getFramType()::__c [5]: 0 insns, 0 push, 0 pop
getFramType()::__c [6]: 0 insns, 0 push, 0 pop
getFramType()::__c [7]: 0 insns, 0 push, 0 pop
