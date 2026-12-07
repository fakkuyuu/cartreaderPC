# AVR comparison

baseline → 12-md-header-next-word

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +10 B  84 → 94  t readHeaderWords_MD(unsigned long, void*, unsigned char)

## Largest increases/decreases in linked symbols
  +10 B  t readHeaderWords_MD(unsigned long, void*, unsigned char)

  +10 B  t readHeaderWords_MD(unsigned long, void*, unsigned char)

## Target function instruction counts and call sites

Baseline:
readHeaderWords_MD(unsigned long, void*, unsigned char) [1]: 40 insns, 0 push, 0 pop

Candidate:
readHeaderWords_MD(unsigned long, void*, unsigned char) [1]: 47 insns, 7 push, 10 pop
