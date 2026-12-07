# AVR comparison

baseline → 05-nes-mmc6-signature

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
   +4 B  0 → 4  t checkMMC6()::signature

## Largest increases/decreases in linked symbols
   +4 B  t checkMMC6()::signature
   -4 B  t applyMmc6RamSize_NES()

   -4 B  t applyMmc6RamSize_NES()
   +4 B  t checkMMC6()::signature

## Target function instruction counts and call sites

Baseline:

Candidate:
checkMMC6()::signature [1]: 0 insns, 0 push, 0 pop
