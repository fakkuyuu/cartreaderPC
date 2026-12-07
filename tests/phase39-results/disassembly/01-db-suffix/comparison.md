# AVR comparison

baseline37 → 01-db-suffix

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +20 B  0 → 20  t setDbSaveTitle(char const*)::suffixes
  -20 B  246 → 226  t setDbSaveTitle(char const*)

## Largest increases/decreases in linked symbols
  +38 B  t strcasecmp_P
  +20 B  t setDbSaveTitle(char const*)::suffixes
  -20 B  t setDbSaveTitle(char const*)

  -20 B  t setDbSaveTitle(char const*)
  +20 B  t setDbSaveTitle(char const*)::suffixes
  +38 B  t strcasecmp_P

## Target function instruction counts and call sites

Baseline:
setDbSaveTitle(char const*) [1]: 116 insns, 0 push, 0 pop

Candidate:
setDbSaveTitle(char const*) [1]: 109 insns, 0 push, 0 pop
setDbSaveTitle(char const*)::suffixes [1]: 1 insns, 0 push, 0 pop
