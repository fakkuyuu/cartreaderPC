# AVR comparison

baseline37 → 12-sd-init

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols

## Largest increases/decreases in linked symbols
   +6 B  d CSWTCH.968
   -6 B  d CSWTCH.970

   -6 B  d CSWTCH.970
   +6 B  d CSWTCH.968

## Target function instruction counts and call sites

Baseline:
HybridSdFs::beginPhysical(unsigned char) [clone .constprop] [1]: 156 insns, 9 push, 7 pop

Candidate:
HybridSdFs::beginPhysical(unsigned char) [clone .constprop] [1]: 156 insns, 9 push, 7 pop
