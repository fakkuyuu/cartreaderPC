# AVR comparison

baseline37 → 11-root-path

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  -88 B  88 → 0  t openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)
  +74 B  0 → 74  t openRemoteDatabase(PcFsFile&, char const*, unsigned char)
   -2 B  330 → 328  t HybridFsFile::open(char const*, unsigned char)

## Largest increases/decreases in linked symbols
  +74 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned char)
   +6 B  d CSWTCH.971
   +2 B  t HybridSdFs::chdir(char const*) [clone .constprop]
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   -6 B  d CSWTCH.970
  -88 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)

  -88 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)
   -6 B  d CSWTCH.970
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   +2 B  t HybridSdFs::chdir(char const*) [clone .constprop]
   +6 B  d CSWTCH.971
  +74 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned char)

## Target function instruction counts and call sites

Baseline:
HybridFsFile::open(char const*, unsigned char) [1]: 154 insns, 7 push, 10 pop
  rcall <openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)>, nearby register setup: movw r20, r12, movw r24, r16
openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char) [1]: 41 insns, 0 push, 0 pop
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop

Candidate:
HybridFsFile::open(char const*, unsigned char) [1]: 153 insns, 7 push, 10 pop
  rcall <openRemoteDatabase(PcFsFile&, char const*, unsigned char)>, nearby register setup: movw r24, r16
openRemoteDatabase(PcFsFile&, char const*, unsigned char) [1]: 35 insns, 0 push, 0 pop
  rcall <physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv]>, nearby register setup: movw r20, r22, ldi r22, 0x40, ldi r23, 0x00, movw r24, r28
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop
