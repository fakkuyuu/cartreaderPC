# AVR comparison

baseline → 06-gb-mapper-byte-range

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  -16 B  412 → 396  t showCartInfo_GB()

## Largest increases/decreases in linked symbols
  -16 B  t showCartInfo_GB()

  -16 B  t showCartInfo_GB()

## Target function instruction counts and call sites

Baseline:
showCartInfo_GB() [1]: 173 insns, 2 push, 2 pop
showCartInfo_GB()::__c [1]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [2]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [3]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [4]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::mapperRanges [1]: 2 insns, 0 push, 0 pop
showCartInfo_GB()::names [1]: 2 insns, 0 push, 0 pop
showCartInfo_GB()::romSizeLabels [1]: 1 insns, 0 push, 0 pop

Candidate:
showCartInfo_GB() [1]: 165 insns, 0 push, 0 pop
showCartInfo_GB()::__c [1]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [2]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [3]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::__c [4]: 0 insns, 0 push, 0 pop
showCartInfo_GB()::mapperRanges [1]: 2 insns, 0 push, 0 pop
showCartInfo_GB()::names [1]: 2 insns, 0 push, 0 pop
showCartInfo_GB()::romSizeLabels [1]: 1 insns, 0 push, 0 pop
