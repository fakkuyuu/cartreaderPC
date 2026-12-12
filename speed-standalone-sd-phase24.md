# Phase 23/24: shared physical-SD FASTCRC and ordinary SNES FASTCRC

Combined implementation at the user's request. Base phase 22
4a029b838b1e99b4dbd53cd97a62aa7ec293410a. Isolated experiment, no merge,
skip CI, unchanged PC EXE.

## Hardware baseline supplied by the user

Phase 22 HW3:

| GBA CRC mode | Flash | Static RAM |
| --- | ---: | ---: |
| 0 NORMAL fixed | 195316 | 4939 |
| 1 FAST fixed | 196880 | 4941 |
| 2 selectable | 197924 | 4944 |

Rockman EXE2, 8388608 B, phase 22 FAST fixed: total 24976016 us,
transfer 22951604 us, CRC 98E4F096, checksum 69 OK, DB match, ROM OK,
16383 fused / 1 plain sector, no misses, no sequential fallback.
Phase 21 selectable FAST total 24971180 us. Independent saved-file
SHA-256 comparison is still required before adopting FAST.

## Configuration

Existing OPTION_GBA_SD_CRC_MODE 0/1/2 is unchanged. New
OPTION_SNES_SD_FASTCRC defaults to 0, NORMAL. Set to 1 in Config.h or
use -DOPTION_SNES_SD_FASTCRC=1 for the experimental SNES FAST path.
Use -DOPTION_GBA_SD_CRC_MODE=1 to reproduce the user's GBA FAST-fixed
configuration. These are independent build-time controls. There is no
extra SNES menu item. ENABLE_SNES/ENABLE_GBX control the shared code
through SD_STREAM_FASTCRC_ENABLED.

## Common code

SdFastCrcState owns the raw CRC (zero is valid), accepted byte count,
block-order/size check, rewind reset, and complete length + checked
close operation. GbaSdFastCrcState retains only GBA-specific padding.
The GBA assembly source and original symbol names are unchanged.
sdFastCrcUpdate512 reuses the existing 512-byte Flash-table CRC routine
and existing PcLink::crc32FlashTable; non-AVR fallback uses the existing
physical CRC helper. The supplied-CRC DB lookup and checked physical
close are enabled if either core needs them, including SNES-only builds.
No additional CRC table or sector buffer is allocated.

## SNES

The ordinary SNES menu Read ROM uses the existing readRomBanks_SNES
GPIO loop, six NOPs, bank traversal, display and LED behavior. FAST
is only allowed for LoROM/HiROM with chip types 0,1,2, Nintendo Power
off, exact size/bank agreement, 1-32 Mbit, and a valid physical bank
range. The two special 96-bank split-checksum LoROM titles remain
NORMAL. SA-1, ExHiROM, SuperFX, CX4, S-DD1, SPC7110, S-RTC, other special
chips, unusual sizes/mappings, and other SNES-related modules remain
on their original path. PC storage always retains the original path.

The new branch is chosen before creating any file. Confirm the output
directory, open an empty physical file, check every 512-byte write,
and compute CRC32 and the internal 16-bit checksum over accepted
sectors. The 10/12/20/24 Mbit legacy mirrored checksums multiply only
the tail sum, never the CRC. Require expected byte count, position,
file size, sync/write-error/close success before using the result.
On write/close failure stop; do not silently restart into a different
dump path. Internal checksum errors preserve the existing error/DB
lookup policy (print_Error flags failure and stops offline Auto).
The two normal full-file passes (internal checksum and CRC32) are
omitted only for accepted FAST dumps. CRC/DB rename remain, with
the explicit FASTCRC no-readback label. No SNES GBA-style SPI fusion,
prefetch, dedicated SPI or changed GPIO timings in this phase.
Add [SNES SD total] elapsed_us=... for connected physical SD, in
both modes, from after sdHostBegin through log saving, as in GBA.
FAST is not a full SD readback; it cannot detect every write error
that changes stored bytes without reporting failure.

## Executed tests

- g++ -std=c++11 -O2 -Wall -Wextra -Werror -I Cart_Reader
  pc/test_sd_fastcrc_shared.cpp: 192 accepted mapping plans (both
  mappings, 32 sizes, 3 chip types), 64 complete streams compared
  against independent bitwise CRC and legacy checksum reference,
  mirror/fallback rejection, short write, incomplete/incorrect file
  size/position, failed close, raw-zero and GBA padding/reset tests.
- The existing pc/test_gba_sd_fastcrc.cpp (unchanged Git blob
  6a6849996fef283f08d6c1dcfc566b4cd261e739) rebuilt and passed all
  24 streamed/padded/rewound cases and boundary/raw-zero checks.
- New/modified header and shared test blobs matched the exact local
  tested files by git hash-object.
- g++ -E mode probe: 24 GBA/SNES enabled/disabled core and mode
  combinations, and 3 invalid numeric SNES settings rejected.
- Source-level projection of OPTION_SNES_SD_FASTCRC=0 matches the
  phase 22 SNES tokens except new total timer and equivalent braces;
  mode 1 retains the original NORMAL fallback and PC read path.
- No new assembly; phase 21 GbaSdFastCrcAvr.S is unchanged. Its earlier
  binary model is not claimed as a newly executed test here.
- Full AVR firmware link, actual Flash/RAM, full PC regressions and
  hardware tests were not available in this container. AVR GCC and
  Arduino CLI/library environment were absent and git ls-remote
  failed DNS. The host tests do not establish the firmware build,
  physical mapping or hardware timing. Check all configurations
  and the existing near-PROGMEM CRC table location in the actual ELF.

## Next hardware test

Use the exact previous Windows toolchain/SdFat 2.3.0/global
-DSPI_DRIVER_SELECT=3. Build GBA=1 SNES=0 and GBA=1 SNES=1 for HW3,
preferably HW5 too, and report Flash/static RAM deltas versus 196880/
4941 HW3. Also build GBA=0 SNES=1 to verify independent shared support.
Measure GBA Rockman EXE2 FAST (target about 24.976 s, same CRC and
independent SHA-256). For SNES use the same ordinary LoROM and HiROM
cart in NORMAL (SNES=0) and FAST (SNES=1), compare total time,
internal checksum, CRC32, DB result and independent output hashes.
Expected FAST log [SNES SD FASTCRC] mode=FAST readback=0 bytes=...
and [SNES SD total] elapsed_us=...; no full CRC32 readback profile.
For unsupported carts expect mode=NORMAL reason=unsupported_layout.
Do not adopt or extend to MD/other cores until this measured comparison.
