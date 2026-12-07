# AVR comparison

baseline37 → 04-println

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +114 B  0 → 114  t printlnUnsignedNumber(unsigned long, int) [clone .lto_priv]
  -72 B  80 → 8  t println_Msg(unsigned long)
   +2 B  56 → 58  t println_Msg(char const*)
   +2 B  126 → 128  t println_Msg(__FlashStringHelper const*)

## Largest increases/decreases in linked symbols
 +114 B  t printlnUnsignedNumber(unsigned long, int) [clone .lto_priv]
  +44 B  t Print::println(unsigned long, int)
  +18 B  t Print::print(unsigned char, int) [clone .constprop]
  +12 B  t handlePcMenuInputR82(char, unsigned char, bool&, unsigned char&)
   +6 B  t gbaMenu()
   +4 B  t finishSdFastStream(SdRomFastStream&, SdRomWriteScope&) [clone .lto_priv]
   +4 B  t closePhysicalChecked(FsFile&, bool)
   +4 B  t sdHostFinish()
   +4 B  t pcPrintSdMetricLine(__FlashStringHelper const*, unsigned long)
   +4 B  t snesMenu()
   +4 B  t PcLink::startBenchmarkRate(unsigned long) [clone .lto_priv]
   +4 B  t PcLink::printBenchmarkResult(bool, unsigned long)

  -72 B  t println_Msg(unsigned long)
  -46 B  t Print::println(unsigned long, int) [clone .constprop]
  -36 B  t Print::println(unsigned char, int) [clone .constprop] [clone .isra]
  -36 B  t main
  -14 B  t Print::print(unsigned char, int)
   -4 B  t printPcMenuOptions(__FlashStringHelper const*, char (*) [20], unsigned char)
   -4 B  t drawAlphabetHighlightR102(unsigned char, unsigned char, char const*) [clone .constprop]
   -4 B  t printMenuIndexP20_NES(unsigned char)
   +2 B  t printAndIncrementFolder(bool, bool)
   +2 B  t draw_progressbar(unsigned long, unsigned long, bool, bool)
   +2 B  t updateSdVerifyDisplay() [clone .lto_priv]
   +2 B  t display_Clear()

## Target function instruction counts and call sites

Baseline:
println_Msg(__FlashStringHelper const*) [1]: 52 insns, 0 push, 0 pop
println_Msg(char const*) [1]: 22 insns, 2 push, 2 pop
println_Msg(unsigned long) [1]: 34 insns, 4 push, 4 pop

Candidate:
printlnUnsignedNumber(unsigned long, int) [clone .lto_priv] [1]: 50 insns, 8 push, 8 pop
println_Msg(__FlashStringHelper const*) [1]: 52 insns, 0 push, 0 pop
println_Msg(char const*) [1]: 22 insns, 2 push, 2 pop
println_Msg(unsigned long) [1]: 4 insns, 0 push, 0 pop
  rjmp <printlnUnsignedNumber(unsigned long, int) [clone .lto_priv]>, nearby register setup: ldi r20, 0x0A, ldi r21, 0x00
