# AVR comparison

baseline → 01-nes-hex-validity

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
   +2 B  88 → 90  t decodeNesHeader(char const*, unsigned char*) [clone .lto_priv]

## Largest increases/decreases in linked symbols
   +2 B  t decodeNesHeader(char const*, unsigned char*) [clone .lto_priv]

   +2 B  t decodeNesHeader(char const*, unsigned char*) [clone .lto_priv]

## Target function instruction counts and call sites

Baseline:
decodeNesHeader(char const*, unsigned char*) [clone .lto_priv] [1]: 44 insns, 0 push, 0 pop

Candidate:
decodeNesHeader(char const*, unsigned char*) [clone .lto_priv] [1]: 45 insns, 0 push, 0 pop
