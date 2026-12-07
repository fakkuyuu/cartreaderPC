# AVR comparison

baseline37 → 16-revised-combined

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +140 B  0 → 140  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]
 +108 B  0 → 108  t dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]
  -82 B  6832 → 6750  t readPRG(bool)

## Largest increases/decreases in linked symbols
 +140 B  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]
 +108 B  t dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]
   +6 B  d CSWTCH.975
   +2 B  t write_reg_byte(unsigned int, unsigned char) [clone .lto_priv]
   -6 B  d CSWTCH.970
  -56 B  t main
  -56 B  t PcSerial::available()
  -82 B  t readPRG(bool)

  -82 B  t readPRG(bool)
  -56 B  t main
  -56 B  t PcSerial::available()
   -6 B  d CSWTCH.970
   +2 B  t write_reg_byte(unsigned int, unsigned char) [clone .lto_priv]
   +6 B  d CSWTCH.975
 +108 B  t dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]
 +140 B  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]

## Target function instruction counts and call sites

Baseline:
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop
readPRG(bool) [1]: 3069 insns, 0 push, 0 pop
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop

Candidate:
PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv] [1]: 68 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop
dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop] [1]: 52 insns, 0 push, 0 pop
readPRG(bool) [1]: 3027 insns, 0 push, 0 pop
  rcall <dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x20, ldi r18, 0x00, ldi r20, 0x07, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]>, nearby register setup: ldi r24, 0x00, ldi r18, 0x06, ldi r20, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
  call <dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x06, ldi r20, 0x1F, ldi r22, 0x00, ldi r23, 0x98, ldi r24, 0x20, ldi r25, 0x00
  call <dumpAddrZeroPrgStep2P39_NES(unsigned int, unsigned int, unsigned char, unsigned char, unsigned int) [clone .constprop]>, nearby register setup: ldi r18, 0x00, ldi r20, 0x3F, ldi r22, 0x00, ldi r23, 0x80, movw r24, r14
readPRG(bool)::__c [1]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [2]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [3]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [4]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [5]: 0 insns, 0 push, 0 pop
readPRG(bool)::__c [6]: 0 insns, 0 push, 0 pop
