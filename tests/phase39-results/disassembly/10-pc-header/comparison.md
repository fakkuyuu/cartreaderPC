# AVR comparison

baseline37 → 10-pc-header

Symbol clone numbers are normalized. Nearby register setup is a disassembly excerpt.
An absent symbol may have been inlined or eliminated. Totals come from ELF sections.

## Relevant symbols
 +202 B  0 → 202  t PcLink::readControlHeader(unsigned char, unsigned int, unsigned long, unsigned int, unsigned int&, unsigned int&) [clone .lto_priv]

## Largest increases/decreases in linked symbols
 +202 B  t PcLink::readControlHeader(unsigned char, unsigned int, unsigned long, unsigned int, unsigned int&, unsigned int&) [clone .lto_priv]
   +6 B  d CSWTCH.984
   -6 B  d CSWTCH.970
  -50 B  t PcSerial::available()
  -96 B  t main

  -96 B  t main
  -50 B  t PcSerial::available()
   -6 B  d CSWTCH.970
   +6 B  d CSWTCH.984
 +202 B  t PcLink::readControlHeader(unsigned char, unsigned int, unsigned long, unsigned int, unsigned int&, unsigned int&) [clone .lto_priv]

## Target function instruction counts and call sites

Baseline:
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop

Candidate:
PcLink::readControlHeader(unsigned char, unsigned int, unsigned long, unsigned int, unsigned int&, unsigned int&) [clone .lto_priv] [1]: 99 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [1]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [2]: 0 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [3]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [4]: 1 insns, 0 push, 0 pop
PcLink::tryStart(unsigned int)::__c [5]: 1 insns, 0 push, 0 pop
