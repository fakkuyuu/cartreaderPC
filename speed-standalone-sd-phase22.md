# Phase 22: build-time GBA physical SD CRC selection

Base: phase 21 e5d4b451a028075c0be4e13efe3a3e7e21eafc32.
Isolated branch; no Actions, no PC EXE changes, no integration merge.

## User hardware baseline

Rockman EXE2, 8 MiB, HW3. Phase 20 NORMAL: 32.539 s total,
16.547 s transfer, 13.957 s full readback, Flash 195316 B and static RAM
4939 B (user-reported). Phase 21 FAST: 24.971180 s total, 22.945684 s
transfer including outgoing CRC, 16383 fused and 1 plain sectors,
0 misses, 0 sequential fallback, CRC32 98E4F096, DB match, ROM OK.
Phase 21 HW3 Flash 197924 B (+2608 B vs phase 20). Phase 21 static
RAM and independent saved-file SHA-256 were not supplied.

## Configuration

In Config.h, select OPTION_GBA_SD_CRC_MODE:

| Value | Physical GBA SD verification |
| --- | --- |
| 0 | NORMAL fixed: original full readback; no mode menu |
| 1 | FAST fixed: outgoing CRC + DB; no full readback; no mode menu |
| 2 | Menu selection; NORMAL after reset (default, phase 21 behavior) |

An explicit -DOPTION_GBA_SD_CRC_MODE=0/1/2 overrides the default.
Legacy -DOPTION_GBA_SD_FASTCRC=0 selects 0 when the new mode is not set;
legacy value 1 or absence selects 2. New mode has precedence.
Invalid numeric modes cause a preprocessing error.

Mode 0 compiles out the FASTCRC calls, state, menu, strict-header
branch, checked-close implementation and supplied-CRC wrapper.
GBA's original CRC and writer call paths are restored.
The unused member declaration does not change object layout.
Unreferenced assembly sections are expected to be discarded by the
existing linker's section garbage collection; check the actual ELF.

Mode 1 compiles out the selector, NORMAL-only GBA database invocation,
NORMAL SD prefetch callback and AVR3-only counter/diagnostic. The
sequential SD path is gated by fastEnabled (physical SD and validated
nonzero, 512-byte-aligned size) and dedicated SPI. It can only use the
FAST callback, so there is no reference to the ordinary GBA SD writer
from this path. A missing supplied CRC, unsupported physical size,
short write or failed close is not silently accepted as NORMAL.
The saved header is always read strictly before supplied-CRC DB lookup.

Mode 2 retains phase 21 mode selection, including the unsupported-size
NORMAL fallback. The FASTCRC arithmetic, assembly, prefetch hit validation,
rewind, padding, close checks, and diagnostic counters remain unchanged.
Fixed FAST also retains the original PC transport and PC legacy write
fallback, including its padding path. Shared full-readback CRC code
remains necessary for other cores. Neither fixed build can be assumed
to be the sum of separately removed symbol sizes.

FAST is not full SD verification. The CRC is of outgoing bytes, not all
saved bytes. Compare independent SHA-256 of NORMAL and FAST outputs in
hardware tests. Existing ROM OK in FAST has that limited meaning.

## Verification in this session

- Read phase 21 and phase 20 files by exact commit. Projected the CRC-mode
  preprocessor guards from the final phase 22 sources using a source-level
  checker. In mode 0, GBA.ino, Cart_Reader.ino and PcStorage.cpp match phase
  20 code tokens (ignoring comments/whitespace and two explicit GBA
  forward declarations). In mode 2 they match phase 21 code tokens
  (ignoring comments/whitespace, the moved declarations, and removal of an
  unnecessary void cast). This is source-level checking, not a firmware
  build or a claim of identical linked binaries.
- Mode 1 projection has no selector/menu, old GBA SD prefetch callback,
  AVR3 reference, early poll counter or GBA NORMAL DB invocation;
  FAST CRC callback, strict header, PC retry and PC prefetch remain.
- Extracted the exact configuration block and used g++ -E to verify
  12 valid combinations (including legacy override precedence) and
  3 rejected numeric values (-1, 3, 99).
- Rebuilt the unchanged host C++ state test and ran it: 24 stream,
  padding, rewind combinations and boundary/raw-zero checks passed.
- Reassembled unchanged GbaSdFastCrcAvr.S with clang AVR target,
  extracted both actual function sections and reran the existing
  binary model: 64 plain + 448 fused = 512 cases passed.
  The helper, assembly and both test files have the same Git blob
  hashes as phase 21. This does not establish hardware timing.
- Full Arduino/AVR firmware builds and measured Flash/RAM differences
  are NOT available in this container: the previous AVR GCC 15.2,
  Arduino CLI and libraries are absent, and direct GitHub download
  failed DNS resolution. No hardware test or PC regression run in
  this session.

## Next build and hardware comparison

Use the same Windows toolchain/settings as phase 21, including SdFat
2.3.0 and global -DSPI_DRIVER_SELECT=3. Build the three configurations
for HW3 and preferably HW5. Record Flash/static RAM for each. Use
independent build outputs and identical settings except the mode.
For a mode 1 test, flash the HW3 mode 1 build and choose Read ROM directly;
there is no CRC Mode menu. The phase 21 FAST diagnostic lines should
still appear, and the full CRC readback profile should not appear.
Expect CRC32 98E4F096 and ROM OK for the same Rockman EXE2. Compare
full elapsed to 24.971180 s, and independent file SHA-256 to NORMAL.
For mode 0, verify full readback and compare size to phase 20.
For mode 2, confirm NORMAL after reset and both selectable modes.

Do not infer an exact saving before linking. Fixed FAST removes the
ordinary physical SD writer reference as well as the mode UI; whether
and how much code is reclaimed depends on linked code generation.
