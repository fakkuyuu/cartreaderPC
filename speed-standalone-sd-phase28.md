# Phase 28: specialized GB, MD and N64 AVR SD pipelines

Base phase 27 1b8c68e4a791c799654b741b01956432f828152a.
Independent experimental branch. Skip CI. No host EXE changes.

## Baseline hardware observations
- GB Super Mario Land (World) (Rev 1), 65536 bytes, 1.850148 s,
  write+close 0.590012 s, 125 fused blocks, zero misses,
  checksum 5ECF, CRC 2C27EC70, ROM OK.
- MD Batman Forever (World), 4194304 bytes, second run 32.251292 s,
  write+close 30.170276 s, 8191 fused blocks, zero misses,
  checksum BC5F, CRC DB41F2D5, ROM OK. First run had mismatched
  CRC/checksum; user reports that power cycling after firmware upload
  is sometimes necessary. The cause is not independently established.
- N64 Power League 64 (Japan), 8388608 bytes, 34.879812 s,
  write+close 13.286768 s, CRC AEC21C28, ROM OK, RAM CRC table.
- SNES Mario RPG, phase 26, 12.282908 s transfer, 14.464344 s total,
  CRC 5527071E and checksum 4575, 8128 fused blocks, zero misses.
- SMS currently cannot be tested by user; retain phase 27 C++ path.
Phase 27 linked Flash/static RAM and independent file hashes outstanding.

## Changes
Reuse SdRomPairPipeline's guarded temporary 512 B allocation,
direct-send exact pointer/single-hit contract, checked file close and
miss recovery. Add an optional per-sector specialized kernel callback.
No indirect function calls inside the new hot loops. The former C++
kernels can be selected at compile time for GB and MD independently.

GB: byte address, original PORTF/K, input DDRC and pullups configured
once per callback, RD pulse and original minimum timing preserved.
CRC and byte sum of outgoing sector, next-sector reads on PINC.
No prefetch across the original mapper-controlled bank ranges.

MD: fix the high address ports K/L for each aligned 256-word sector,
vary the low word address via PORTF. Retain PH3, PH6, PJ1, PG5 low/high
order, PINA then PINC reads, CRC during the active read interval.
Sum outgoing big-endian words, excluding the first 512-byte ROM
header via existing pipeline state.

N64: reuse the original setAddress_N64 and extra NOP in the direct
send callback for the next absolute sector. Retain multiplexed
address/data bus direction and ALE order. RD pulse per 16-bit word,
PINK then PINF; CRC calculation during the read wait interval.
Only on a new, exact, aligned physical ROM, after the PC retry path
and successful preallocation/dedicated SPI. Allocate the 512 B
ping-pong buffer instead of the 1024 B RAM CRC table. If not possible,
retain original RAM-table/Flash-table reader. No speculative CRC
acceptance on short writes, duplicate/missed callbacks. The plain
fallback re-latches the requested sector. The N64 existing menu
CRC comparison is retained (raw zero may trigger an extra readback,
not an incorrect CRC). Original fast CRC option required.

GB/MD/N64 ROM progress now uses existing sparse panel refresh option
when connected in physical SD mode. Keep all 20 console/log steps.
No change to PC transport pacing or save progress. GBA, SNES, SMS
core files unchanged; SMS uses the existing shared C++ sender.

## Validation
Assembled exact SdRomPairAvr.S using clang --target=avr
-mmcu=atmega2560. Executed the assembled opcodes with
pc/verify_sd_rom_pair_avr.py, 320 cases per machine (960 total).
Varied source/cart data, raw CRC seeds, table bases including
near-64K table, SPI delays, addresses, unrelated GPIO bits, buffer
ordering and initial registers. Checked output data and CRC, sum,
GPIO transitions and minimum modeled wait cycles, no SPI overwrite,
destination bounds and AVR ABI. Caller setup/latch and real cartridge
timing are outside the model.
At modeled 16-cycle SPI byte: GB 27180 cycles/512 B, MD 26412,
N64 18732. These are kernel-only, not end-to-end estimates.
New standalone object sections: GB 394 B, MD 374 B, N64 262 B,
total 1030 B before linking, not a firmware size delta.
Verified uploaded assembly and verifier blobs match tested files.
Rebuilt existing C++ host tests with -std=c++11 -O2 -Wall -Wextra -Werror:
60 shared-pipeline streams + 4 failure cases, GBA 24 cases,
SNES 192 mapping plans + 64 full streams, 37 write-scope cases +
64 SA-1 plans, fused CRC 8 streams + 9 rejections + 8 models.
Source review checked changed preprocessor nesting.
Full AVR firmware build, linked size, PC regression, physical
cartridge/SD tests and saved-file hash comparisons not run here.

## Build
Same Windows toolchain/SdFat 2.3.0 with global -DSPI_DRIVER_SELECT=3.
Retain preceding phase 27 flags and enable new defaults:
OPTION_GB_SD_AVR=1, OPTION_MD_SD_AVR=1,
OPTION_N64_SD_PREFETCH=1, OPTION_SD_ROM_SPARSE_PROGRESS=1.
N64 requires OPTION_N64_FASTCRC defined and OPTION_SD_ROM_WRITE_FAST=1.
GB/MD require OPTION_SD_OTHER_PREFETCH=1 and OPTION_SD_OTHER_FASTCRC=1.
HW5 new specialized paths are compiled out. Sparse progress remains
independent. Use option 0 individually to compare or disable.
Power cycle after flashing, compare identical carts and modes:
GB 125 fused blocks, MD 8191, N64 16383 if all callbacks hit.
Expected CRCs above; independent saved-file SHA-256 still required.
Record actual HW3/HW5 Flash/static RAM vs phase 27 and all timings.
Prune or disable any path that fails or does not justify size.
