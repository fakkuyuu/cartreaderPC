# AVR comparison

baseline37 → 02-rom-folder

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  -24 B  278 → 254  t createFolder(char const*, char const*, char const*, char const*)

## Largest increases/decreases in linked symbols
  -24 B  t createFolder(char const*, char const*, char const*, char const*)

  -24 B  t createFolder(char const*, char const*, char const*, char const*)

## Target function instruction counts and call sites

Baseline:
createFolder(char const*, char const*, char const*, char const*) [1]: 122 insns, 26 push, 0 pop

Candidate:
createFolder(char const*, char const*, char const*, char const*) [1]: 112 insns, 26 push, 0 pop
