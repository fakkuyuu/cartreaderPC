# AVR comparison

baseline → 02-core-hex-zero

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
  -42 B  80 → 38  t print_Msg_PaddedHexByte(unsigned char)

## Largest increases/decreases in linked symbols
  -42 B  t print_Msg_PaddedHexByte(unsigned char)

  -42 B  t print_Msg_PaddedHexByte(unsigned char)

## Target function instruction counts and call sites

Baseline:
print_Msg_PaddedHexByte(unsigned char) [1]: 37 insns, 1 push, 1 pop

Candidate:
print_Msg_PaddedHexByte(unsigned char) [1]: 19 insns, 1 push, 1 pop
