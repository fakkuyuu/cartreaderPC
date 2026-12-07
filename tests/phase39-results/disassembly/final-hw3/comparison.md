# AVR comparison

baseline37 → hw3

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +114 B  0 → 114  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]
 -104 B  104 → 0  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]
  -88 B  88 → 0  t openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)
  +88 B  0 → 88  t print_Msg(unsigned long, int)
  -74 B  74 → 0  t print_Msg(unsigned char, int) [clone .constprop]
  +74 B  0 → 74  t openRemoteDatabase(PcFsFile&, char const*, unsigned char)
  -62 B  70 → 8  t print_Msg(unsigned long)
  -26 B  6832 → 6806  t readPRG(bool)
  -24 B  278 → 254  t createFolder(char const*, char const*, char const*, char const*)
   -2 B  330 → 328  t HybridFsFile::open(char const*, unsigned char)

## Largest increases/decreases in linked symbols
 +114 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]
  +88 B  t print_Msg(unsigned long, int)
  +74 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned char)
  +12 B  t eraseSRAM(unsigned char) [clone .isra]
  +10 B  t getFramType()
  +10 B  t main
   +6 B  d CSWTCH.971
   +2 B  t HybridSdFs::chdir(char const*) [clone .constprop]
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   -4 B  t print_Msg_PaddedHexByte(unsigned char)
   -6 B  d CSWTCH.970
  -24 B  t createFolder(char const*, char const*, char const*, char const*)

 -104 B  t dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]
  -88 B  t openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)
  -74 B  t print_Msg(unsigned char, int) [clone .constprop]
  -62 B  t print_Msg(unsigned long)
  -26 B  t readPRG(bool)
  -24 B  t createFolder(char const*, char const*, char const*, char const*)
   -6 B  d CSWTCH.970
   -4 B  t print_Msg_PaddedHexByte(unsigned char)
   -2 B  t HybridFsFile::open(char const*, unsigned char)
   +2 B  t HybridSdFs::chdir(char const*) [clone .constprop]
   +6 B  d CSWTCH.971
  +10 B  t getFramType()

## Target function instruction counts and call sites

Baseline:
HybridFsFile::open(char const*, unsigned char) [1]: 154 insns, 7 push, 10 pop
  rcall <openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char)>, nearby register setup: movw r20, r12, movw r24, r16
PcLink::sendMdInlineCrc32FastFrame(unsigned long, unsigned char, void (*)(unsigned long), unsigned long const*) [1]: 164 insns, 14 push, 14 pop
createFolder(char const*, char const*, char const*, char const*) [1]: 122 insns, 26 push, 0 pop
dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop] [1]: 50 insns, 0 push, 0 pop
openRemoteDatabase(PcFsFile&, char const*, unsigned int, unsigned char) [1]: 41 insns, 0 push, 0 pop
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop
print_Msg(__FlashStringHelper const*) [1]: 21 insns, 2 push, 2 pop
print_Msg(char const*) [1]: 18 insns, 2 push, 2 pop
print_Msg(unsigned char, int) [clone .constprop] [1]: 34 insns, 4 push, 4 pop
print_Msg(unsigned long) [1]: 32 insns, 4 push, 4 pop
readPRG(bool) [1]: 3069 insns, 0 push, 0 pop
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0xFF, ldi r21, 0x00, movw r22, r16
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x01, ldi r20, 0xFF, ldi r21, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0x1F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x80, ldi r18, 0x03, ldi r20, 0x0F, ldi r21, 0x00, ldi r22, 0x83, ldi r23, 0x80
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x84, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x80, ldi r24, 0x08, ldi r25, 0x00
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop

Candidate:
HybridFsFile::open(char const*, unsigned char) [1]: 153 insns, 7 push, 10 pop
  rcall <openRemoteDatabase(PcFsFile&, char const*, unsigned char)>, nearby register setup: movw r24, r16
PcLink::sendMdInlineCrc32FastFrame(unsigned long, unsigned char, void (*)(unsigned long), unsigned long const*) [1]: 164 insns, 14 push, 14 pop
createFolder(char const*, char const*, char const*, char const*) [1]: 112 insns, 26 push, 0 pop
dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop] [1]: 55 insns, 0 push, 0 pop
openRemoteDatabase(PcFsFile&, char const*, unsigned char) [1]: 35 insns, 0 push, 0 pop
  rcall <physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv]>, nearby register setup: movw r20, r22, ldi r22, 0x40, ldi r23, 0x00, movw r24, r28
physicalRootPath(char*, unsigned int, char const*) [clone .lto_priv] [1]: 26 insns, 0 push, 0 pop
print_Msg(__FlashStringHelper const*) [1]: 21 insns, 2 push, 2 pop
print_Msg(char const*) [1]: 18 insns, 2 push, 2 pop
print_Msg(unsigned long) [1]: 4 insns, 0 push, 0 pop
  rjmp <print_Msg(unsigned long, int)>, nearby register setup: ldi r20, 0x0A, ldi r21, 0x00
print_Msg(unsigned long, int) [1]: 41 insns, 7 push, 7 pop
readPRG(bool) [1]: 3061 insns, 0 push, 0 pop
  rcall <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x00, ldi r20, 0x07, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0xFF, ldi r21, 0x00, movw r22, r16
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x01, ldi r20, 0xFF, ldi r21, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r16, 0x00, ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0x1F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x80, ldi r18, 0x03, ldi r20, 0x0F, ldi r21, 0x00, ldi r22, 0x83, ldi r23, 0x80
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x06, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x06, ldi r20, 0x1F, ldi r21, 0x00, ldi r22, 0x00, ldi r23, 0x98, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r17, 0x40, ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x84, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x02, ldi r20, 0xFF, ldi r21, 0xFF, ldi r22, 0x00, ldi r23, 0x80, ldi r24, 0x08, ldi r25, 0x00
  call <dumpAddrZeroPrg_NES(unsigned int, unsigned int, unsigned int, unsigned char, unsigned int, unsigned int, unsigned int) [clone .constprop]>, nearby register setup: mov r15, r1, ldi r16, 0x00, ldi r17, 0x80, ldi r18, 0x00, ldi r20, 0x3F, ldi r21, 0x00, movw r22, r16, movw r24, r12
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
