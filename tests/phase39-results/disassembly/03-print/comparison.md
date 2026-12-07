# AVR comparison

baseline37 → 03-print

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  +88 B  0 → 88  t print_Msg(unsigned long, int)
  -74 B  74 → 0  t print_Msg(unsigned char, int) [clone .constprop]
  -62 B  70 → 8  t print_Msg(unsigned long)

## Largest increases/decreases in linked symbols
  +88 B  t print_Msg(unsigned long, int)
  +12 B  t eraseSRAM(unsigned char) [clone .isra]
  +10 B  t getFramType()
  +10 B  t main
   -4 B  t print_Msg_PaddedHexByte(unsigned char)
  -62 B  t print_Msg(unsigned long)
  -74 B  t print_Msg(unsigned char, int) [clone .constprop]

  -74 B  t print_Msg(unsigned char, int) [clone .constprop]
  -62 B  t print_Msg(unsigned long)
   -4 B  t print_Msg_PaddedHexByte(unsigned char)
  +10 B  t getFramType()
  +10 B  t main
  +12 B  t eraseSRAM(unsigned char) [clone .isra]
  +88 B  t print_Msg(unsigned long, int)

## Target function instruction counts and call sites

Baseline:
print_Msg(__FlashStringHelper const*) [1]: 21 insns, 2 push, 2 pop
print_Msg(char const*) [1]: 18 insns, 2 push, 2 pop
print_Msg(unsigned char, int) [clone .constprop] [1]: 34 insns, 4 push, 4 pop
print_Msg(unsigned long) [1]: 32 insns, 4 push, 4 pop

Candidate:
print_Msg(__FlashStringHelper const*) [1]: 21 insns, 2 push, 2 pop
print_Msg(char const*) [1]: 18 insns, 2 push, 2 pop
print_Msg(unsigned long) [1]: 4 insns, 0 push, 0 pop
  rjmp <print_Msg(unsigned long, int)>, nearby register setup: ldi r20, 0x0A, ldi r21, 0x00
print_Msg(unsigned long, int) [1]: 41 insns, 7 push, 7 pop
