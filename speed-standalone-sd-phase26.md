# Phase 26: SNES fused write and FASTCRC for GB, MD and SMS

Base: phase 25 94b61b49eb4c8c89b8392cc92deb5aaaf839131a.
Independent experiment branch, skip CI; no host EXE changes.

## Baseline

User verified phase 25 HW3 and HW5 builds: 199828/4941 B and
194912/4961 B Flash/static RAM respectively. HW3 increase versus
phase 24 was 1422 B Flash and zero static RAM. Mario RPG (SA-1,
4194304 B) ran in FAST mode with dedicated SPI and preallocation:
25.122784 s total, 22.942428 s save, 6.622356 s SD write+close.
Checksum 4575, CRC32 5527071E, DB match, ROM OK. Phase 24 NORMAL
total 43.646232 s. Independent saved-file SHA-256 still outstanding.

## Configuration

For comparison with the preceding hardware test, build with:
- OPTION_GBA_SD_CRC_MODE=1
- OPTION_SNES_SD_FASTCRC=1
- OPTION_SD_ROM_COMMON_SETUP=1
- OPTION_SD_ROM_WRITE_FAST=1
- OPTION_SNES_SD_PREFETCH=1 (new, default 1)
- OPTION_SD_OTHER_FASTCRC=1 (new, default 1)

GBA and SNES CRC mode defaults remain unchanged. Setting
OPTION_SNES_SD_PREFETCH=0 disables the new ping-pong callback while
retaining the combined CRC+sum block routine. Setting
OPTION_SD_OTHER_FASTCRC=0 disables the new GB/MD/SMS stream CRC.
NORMAL and unsupported layouts keep their existing readbacks.

## Changes

SNES FAST eligible ordinary LoROM/HiROM and SA-1 share a new
512-byte raw CRC32 + unsigned 16-bit sum AVR kernel. Dedicated HW3
with driver 3, successful preallocation, and sufficient heap/stack
gap can allocate a second 512-byte buffer. The synchronous exact
512-byte SPI-send callback computes outgoing CRC and sum while
reading the next sector in the same ROM bank. The AVR CRC work
also supplies at least the original six-NOP address settling time.
No prefetch across bank boundaries, and no speculative CRC or sum
committed unless the full write and exactly one callback succeeded.
Misses, final sectors, HW5, and insufficient RAM use the plain
combined CRC+sum kernel. The legacy NORMAL bank reader is unchanged.
Mirrored internal checksums use the existing sector weighting.
The scope closes and restores SPI before verification. One
additional callback pointer is required on the HW3 fused path;
there is no new static sector buffer or CRC table.

GB/GBC, MD and SMS/GG/SG1000 opt into a common sequential physical
ROM stream CRC for the previously audited length/mapping conditions.
GB retains the existing internal checksum exclusion of eepbit[6:7].
MD retains its existing internal checksum and 1024 B batch writes.
SMS retains the original bank switch and payload order. FAST stream
acceptance requires full writes in order, expected byte count, exact
file position/length and checked close. PC storage, SRAM writes
and unsupported layouts use their original verification routes.
GB and SMS now emit SD measurement/result logs for ROM reads.
GBA and N64 core source files are unchanged.

## Validation and limitations

Previous implementation pass reported 512 instruction-model cases
(64 plain, 448 fused) on the assembled AVR object, covering CRC,
sum, SPI output, address settling, prefetched data and ABI.
The committed verifier is pc/verify_sd_fastcrc_sum_avr.py. The
shared-stream and bank/prefetch models are in
pc/test_sd_fastcrc_fused.cpp. Existing phase 25 host regression
tests were reported passing. Source review verified the normal
SNES bank reader matches phase 22, callback clearing and boundary
guards, and balanced preprocessing conditionals. No complete
AVR firmware build, linked size measurement, PC regression run,
or hardware test of phase 26 has been completed. These host/model
checks are not physical SD verification. FAST verifies the
outgoing bytes, not every byte subsequently stored on the card.

## Hardware test

Use the same Windows compiler and SdFat 2.3.0 with global
-DSPI_DRIVER_SELECT=3 for HW3/HW5. Record Flash/static RAM delta
against phase 25 and verify the correct commit was flashed.
For Mario RPG expect:
  [SD ROM write] preallocate=1 dedicated=1 ...
  [SNES SD pipeline] enabled=1 fused_blocks=8128 misses=0
  [SNES SD FASTCRC] mode=FAST readback=0 bytes=4194304
The fused count assumes every eligible callback hits; 64 bank-end
sectors are plain. If the allocation is refused or callbacks miss,
report the actual counts instead. Compare total vs 25.122784 s.
Verify checksum 4575, CRC32 5527071E, independent SHA-256.
For Super Mahjong Taikai expect CRC 91A6D452/checksum 4E38;
phase 24 FAST total 7.362576 s (512 KiB).
Test GB, MD and SMS with the same carts in NORMAL and FAST,
including exact saved-file hashes. Recheck GBA Rockman EXE2
against its existing FAST speed and CRC 98E4F096. Measure the
new options on/off before deciding adoption or pruning.
