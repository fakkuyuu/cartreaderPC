# AVR comparison

baseline → 15-pc-physical-root-join

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols

## Largest increases/decreases in linked symbols
   +6 B  d CSWTCH.969
   -2 B  t eraseSRAM(unsigned char) [clone .isra]
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   -4 B  t visitSramMapping_SNES(void (*)(unsigned char, long, long, unsigned char), unsigned char, bool) [clone .lto_priv]
   -6 B  d CSWTCH.971
   -8 B  t openPhysicalRelative(FsFile&, char const*, unsigned char)

   -8 B  t openPhysicalRelative(FsFile&, char const*, unsigned char)
   -6 B  d CSWTCH.971
   -4 B  t visitSramMapping_SNES(void (*)(unsigned char, long, long, unsigned char), unsigned char, bool) [clone .lto_priv]
   -2 B  t eraseSRAM(unsigned char) [clone .isra]
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   +6 B  d CSWTCH.969

## Target function instruction counts and call sites

Baseline:
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop

Candidate:
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop
