# AVR comparison

baseline37 → 15-pc-header-bytes

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +140 B  0 → 140  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]

## Largest increases/decreases in linked symbols
 +140 B  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]
   +6 B  d CSWTCH.975
   -6 B  d CSWTCH.970
  -56 B  t main
  -56 B  t PcSerial::available()

  -56 B  t main
  -56 B  t PcSerial::available()
   -6 B  d CSWTCH.970
   +6 B  d CSWTCH.975
 +140 B  t PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv]

## Target function instruction counts and call sites

Baseline:
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop

Candidate:
PcLink::readControlBytesP39(unsigned char*, unsigned long, unsigned int&) [clone .lto_priv] [1]: 68 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop
