# Phase 29: tighter five-core FASTCRC write kernels

Base phase 28 68cafc7ad816ca53f9395a8fe961a075f55a68d6.
Independent experiment, skip CI, no EXE changes.
HW3 phase 28 user build: 206498 B Flash, 4945 B static RAM.
HW5: 196654 B Flash, 4961 B static RAM.

## Implementation
One shared C++/assembly option OPTION_SD_FASTCRC_TIGHT (default 1)
in Cart_Reader/SdFastCrcTightConfig.h. Change that header or pass
-DOPTION_SD_FASTCRC_TIGHT=0 globally to C++ AND assembly for A/B.
Do not set it only in a single .ino/C++ compilation unit.
Option 0 selects the original five poll-based kernels. Option 1
compiles those old fused sections out, preserving unaligned plain CRC
and all NORMAL readback routines. No second CRC table or RAM table.
On dedicated HW3, align the existing IEEE Flash table to 256 B; remove
one address calculation instruction per byte. The wrapper checks the
actual near pointer alignment before arming a tight hook. As in prior
code, the entire table must remain below the AVR 64 KiB program-memory
boundary; check its linked ELF address and alignment before flashing.

The SPI driver checks the live SPCR/SPSR after the SdFat transaction
starts. Only enabled master, mode 0, MSB first, SPI IRQ disabled,
F_CPU/2 qualifies. If not, clear the candidate and use ordinary
poll-based SPI send, plain CRC and the original next-sector read.
Old NORMAL and SMS C++ callbacks do not request this guard. Tight
kernels read SPSR after at least 21 modeled cycles (16 MHz CPU,
8 MHz SPI: 16 nominal cycles/byte), avoiding the redundant polling
branch while maintaining SPIF acknowledgement. Final byte always
uses a real SPIF poll and SPDR drain. No SPI clock change. If a
nonstandard configuration can change SPI or cartridge GPIO in an ISR,
disable the new option; the synchronous cartridge bus is assumed
exclusive during the callback.

GBA/N64 cache RD-high and RD-low port values once per sector; preserve
unrelated bits and the original read order. MD caches PH/PJ masks while
preserving CE/RD/PJ/PG assertion/release order, same word addresses and
big-endian checksum excluding header. GB/SNES use two 256-byte
address pages per aligned next sector, retaining the existing bank
boundary restriction. GB moves byte sum and CRC-index generation
into the four-cycle address-settle interval. CRC and all checksums
remain exact. Plain fallback, file size/close checks, padding/rewind,
mapper changes and callback acceptance are unchanged. SMS is unchanged
functionally, including its former generic loop.

## Actual local tests
clang -target avr -mmcu=atmega2560 -c Cart_Reader/SdFastCrcTightAvr.S
pc/verify_sd_fastcrc_tight_avr.py executed the actual ELF instruction
sections: 144 cases per core, 720 total. Varied source/cartridge data,
CRC seeds, aligned table bases including 0xfc00, addresses including
page boundaries, 16/17/18 cycle SPI latency, interrupt-like elapsed
cycle additions, original unrelated GPIO bits and buffer ordering.
Verified transmitted and prefetched bytes, zlib CRC32, sums, minimum
explicit bus setup/read/high intervals, GPIO ordering, SPIF status
acknowledgement before every following SPDR write, final drain,
destination guards and ABI register preservation. This is not a real
cartridge timing or electrical test.
g++ -std=c++11 -O2 -Wall -Wextra -Werror -ICart_Reader
pc/test_sd_fastcrc_tight_guard.cpp: 1027 cases ON and 1027 OFF,
including all SPCR and SPI2X settings, invalidation at send time,
exact pointer/length, duplicate and short write.
Verified exact tested assembly, verifier, driver, prefetch/pipeline
headers and guard-test blob hashes. New .S has no code when option=0.
Whole Arduino firmware link and PC/hardware regression NOT run.
No Flash/static RAM measurement for this commit.

## Cycle and speed hypothesis
At 16/17-cycle SPI, no injected delay, per 512-byte fused sector:
core | phase21/26/28 kernel cycles (previous reported model) | phase29 cycles | min status cycles | min consecutive SPDR cycles
GBA | 18710 | 15653 | 21 | 24
SNES | 20012 | 16461 | 28 | 31
GB | 27180 | 18515 | 32 | 35
MD | 26412 | 20059 | 23 | 26
N64 | 18732 | 15685 | 21 | 24
New object sections 208 + 266 + 310 + 336 + 244 = 1364 B.
Prior corresponding five sections reported 1548 B, difference -184 B
before linking. Alignment may add padding; driver adds a flag on HW3.
Do not infer linked size from standalone object text.
Assuming identical non-kernel timing and fused counts, GBA 8 MiB
22.978 s -> ~19.85 s (~413 KiB/s), N64 8 MiB 23.099 s -> ~19.98 s
(~410 KiB/s), SNES 4 MiB 12.283 s -> ~10.48 s (~391 KiB/s),
MD 4 MiB 15.666 s -> ~12.41 s (~330 KiB/s),
GB 1 MiB 4.563 s -> ~3.49 s (~294 KiB/s).
These are arithmetic estimates based on earlier modeled cycles
and hardware logs, not measured phase 29 performance.

## Hardware test
Retain phase 28 configuration with FASTCRC enabled and global
-DSPI_DRIVER_SELECT=3, same Windows toolchain and SdFat 2.3.0.
Verify linked near Flash table placement (256 B aligned, ending
before 0x10000) and only one definition of each fused symbol.
Record HW3/HW5 linked Flash and static RAM versus phase 28.
Power cycle after firmware write. Use the same ROMs/card/EXE.
GBA Rockman EXE2 (8 MiB) CRC 98E4F096, expect 16383 fused blocks.
N64 Power League 64 (8 MiB) CRC AEC21C28, expect 16383.
SNES Mario RPG (4 MiB) CRC 5527071E and checksum 4575, expect 8128.
MD Batman Forever (4 MiB) CRC DB41F2D5 and checksum BC5F, expect 8191.
GB Beatmania GB 2 (1 MiB) CRC 59BEB372 and checksum F0C5, expect 1985.
Expect no misses when the exact SPI/table conditions hold. Any miss
must fall back without accepting speculative CRC. Compare independent
saved-file SHA-256 with a known-good dump; repeat and test legacy
NORMAL, PC, HW5, unusual mappers and slow SPI before adoption.
FASTCRC is not full physical saved-file readback.
