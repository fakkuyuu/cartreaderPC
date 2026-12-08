# Phase 47: reclaim Flash without removing cores or fast transport

Base: f2a3398d1a11766eb25f34b96b6b5b358641d7e1 (phase 46). This is a new size-reduction experiment, not an overwrite of the prior speed branches or upstream PR. No changes to Config.h, host EXE, firmware transport modes, fused SD AVR kernels, CRC algorithms, or feature/module selection. [skip ci].

## Reference hardware evidence

User's HW3 measurements, same cartridges, one run each: phase45 -> phase46 PCE 247.4 -> 283.5 KiB/s (256 KiB), WS 386.3 -> 410.0 KiB/s (4 MiB). CRC32/DB match, WS internal checksum match, scheduled=1, no prefetch misses. PC 173.3/182.7 KiB/s; PC ROM hashes match phase45. SD SHA256 not yet independently checked. User reports phase46 Flash +48 B, static RAM unchanged; exact full-size phase46 baseline not supplied.

## First structural size recovery

NES readPRG/readCHR contain many simple mapper cases differing only in a bank-register address, bank count, bit shift/mask and dump range. Convert 45 PRG and 35 CHR mapper IDs (61 original case groups) into 60 unique shared six-byte recipes and 80 packed two-byte mapper/recipe IDs: 520 B of PROGMEM. Look up once, then use one common bank loop. Preserve the exact uint16 address wrap, byte truncation, PRG addition versus CHR OR, count scaling, stride, and original start/end/base parameters. The actual write_prg_byte/dumpBankPRG/dumpBankCHR functions and per-512-byte/per-byte loops are unchanged. Keep special bank/multi-register/MMC3/bus-conflict/pulse paths, unsupported ID behavior, menus, mapper list, saves, original completion sequence and all other cores. No heap or static RAM allocation; a small stack-local job (sizeof depends on ABI) is used. Do not assume equal stack usage without the complete link. OPTION_NES_PACKED_BANK_RECIPES=0 compiles the original switch cases for A/B.

## Actual tests run

- Extracted original simple cases from phase46; checked generated header and legacy fixture hashes against the locally tested files.
- g++ -O2 -std=c++11 -Wall -Wextra -Werror tests/phase47/nes_bank_compare.cpp: all 131072 mapper/direction dispatches (all 65536 IDs x PRG/CHR), 1120 mapped size traces (14 powers of two x 80), 2785076 ordered register writes and dump-range events match. The test uses the original operation helpers as the reference and the new shared table/loop as candidate. The trace is not a cartridge electrical/timing simulation.
- Independent AVR component size comparison: Clang 17, target avr, atmega2560, -Os -ffreestanding -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections, minimal AVR headers for uint types and PROGMEM lpm reads, external mocks for write_prg_byte and dumpBankPRG/CHR. Same isolated legacy and new dispatcher scope. Sum of .text* and .progmem.data: 3256 -> 1164 bytes (-2092 bytes). A second design that routed to the existing seven helper functions was 1858 bytes (-1398); its trace also passed, but it was not adopted in this Flash-priority candidate. Note that some existing helper functions are still used by nonconverted firmware cases; the isolated 2092 B difference is NOT a measured whole-firmware reduction. GCC15.2/LTO can also differ from Clang.
- Complete Arduino AVR GCC link, HW3/HW5 size and static RAM, all-core regressions and NES hardware parity remain pending; no new HEX produced. No Actions triggered. The local environment lacks the Arduino/avr-gcc toolchain and direct repository network access. Do not substitute an isolated-object number for firmware Flash.

## Adoption and next iterations

Build base and candidate with identical enabled cores (include PCE and WS as in the user's actual configuration), SPI_DRIVER_SELECT=3, verbose setting and GCC15.2/link flags. Compare actual .text + .data and .data + .bss + .noinit; compare standard and verbose builds separately. Verify representative simple PRG/CHR modes (e.g. 9/10/66/79/200/213/286) and a complex nonconverted MMC3 cartridge against known-good ROM hashes, PC/SD speed and save operations. The shared dispatch adds control work at bank boundaries only; measure physical speed and do not claim exact timing parity until tested. Keep phase46 available for rollback. This is the first structural tranche toward 5-10 KiB, not a claim that the total target is already reached.
