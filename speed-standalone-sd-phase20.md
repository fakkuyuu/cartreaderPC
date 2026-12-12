# Phase 20: separate GBA SD setup diagnostics and recover SRAM

## Scope and baseline

- Task branch: `experiment/speed-standalone-sd-phase20`.
- Starting commit: `18c794fe10ce4a9f90ab6c5adc08369aaeeafdf5`. Its only change after firmware `82ddbccc6c8df5dd36b9a7f36e672f642d3c7290` is the phase 19 size record.
- This is an isolated firmware experiment. No main/integration branch update, GitHub Actions dispatch, EXE rebuild, or hardware upload was performed.
- Companion EXE and transfer settings: the same ones used by the user for phase 19 ROM/227. The exact EXE file hash/version was not supplied; no replacement EXE is required.
- Retain the inherited test Config hardware/core selections. The actual upstream V15.5 Config was read, but this experiment does not prepare a release configuration or overwrite the user's HW3 settings.
- All phase 19 functional paths and prior firmware fixes are retained. This change does not alter the AVR3 writer, full SD CRC32 readback, probes/fallback, preallocation, padding, prefetch, or shared-SPI restoration policy.

## User's phase 19 hardware observation

One HW3 run of Rockman EXE2 reported directory `GBA/ROM/ROCKMAN_EXE2/227/`, 8,388,608 bytes, header checksum `69 -> OK`, CRC32 `98E4F096`, and database title `Battle Network - Rockman EXE 2 (Japan).gba`. The log reports ROM OK, full CRC readback, restored SPI, no sequential fallback, and no prefetch misses. The SD contents were not independently inspected here.

| Timing | Phase 18 | Phase 19 | Difference |
| --- | ---: | ---: | ---: |
| Before open | 1.332996 s | 1.106588 s | -0.226408 s |
| ROM transfer | 16.082056 s | 16.106152 s | +0.024096 s |
| CRC profile elapsed | 13.957068 s | 13.957064 s | -0.000004 s |
| Full elapsed | 32.281052 s | 32.067784 s | -0.213268 s |

These are single-run observations, not isolated measurements of the three phase 19 features. In particular, relative file open occurs after the `before_open_us` measurement boundary. The phase 19 sampled heap/stack gaps 2,267/1,096 bytes are samples, not a measured worst-case watermark.

## Implementation

`OPTION_GBA_SD_SETUP_DETAIL_PROFILE` defaults to **0**. It compiles out the setup substage timestamps, report, time arithmetic, and detailed diagnostic fields. The original `before_open_us` boundary remains, as do transfer timing, CRC timing/result, and full elapsed time.

`SdDumpDirNoTiming` and `SdDumpDirTiming` use one shared filesystem/SPI control implementation. The lean instantiation has no clock or timing report. Both preserve mkdir/exists/chdir call order, shared-mode fallback if dedicated-mode entry fails, original dedicated state, restoration on failure, and restoration-error priority. `createRomFile_GBA` remains noinline. The fast-UI condition remains connected physical storage and is independent of the new profiling option.

Dot and dotdot rejection now compares characters directly, preserving the same accepted paths without an AVR SRAM-backed `".."` literal. Empty/null names, separators, mismatched directories, and excessive lengths remain rejected. The short-circuit condition reads `name[2]` only after confirming a non-NUL second dot.

The PC test fixture now sends HELLO before console records. The previous test failed identically on parent `18c794f` because all its console records were rejected before HELLO; only the test initialization changed. Production PC sources and the EXE are unchanged.

## Build measurements (Linux comparison environment)

**These absolute sizes do not match the user's Windows Arduino Builder baseline. Compare rows within this table, not across build environments.** No Windows phase 20 size or phase 20 hardware timing is claimed.

Portable V15.5 provides Arduino AVR core 1.8.3 and its libraries, including SdFat 2.3.0 and U8g2 2.35.30. The local compiler is Linux AVR GCC 15.2.0, Binutils 2.45, avr-libc 2.2.1; builder is Arduino CLI 1.6.0 with IDE version define 10819. Optimization is `-Os -flto -mcall-prologues`, link flags include `--gc-sections --relax -flto-partition=none`. `-DSPI_DRIVER_SELECT=3` applies to C/C++/assembly, including SdFat. HW5 builds change only the hardware selection in independent build copies.

Flash is `.text + .data`; static RAM is `.data + .bss + .noinit`. All ten full AVR builds completed successfully.

| Build | Flash | Static RAM | Comparison |
| --- | ---: | ---: | --- |
| Phase 18 HW3 | 195,346 B | 4,919 B | Local baseline |
| Phase 19 HW3 | 196,232 B | 4,923 B | +886 B / +4 B vs phase 18 |
| Phase 20 HW3, detail OFF, before dot fix | 195,740 B | 4,923 B | -492 B / 0 B vs phase 19 |
| Phase 20 HW3, detail ON | 196,224 B | 4,919 B | -8 B / -4 B vs phase 19 |
| **Phase 20 HW3, default** | **195,732 B** | **4,919 B** | **-500 B / -4 B vs phase 19** |
| Phase 20 HW3, only dedicated setup OFF | 195,634 B | 4,919 B | -98 B / 0 B vs phase 20 default |
| Phase 20 HW3, only relative open OFF | 195,518 B | 4,919 B | -214 B / 0 B vs phase 20 default |
| Phase 20 HW3, only fast UI OFF | 195,692 B | 4,919 B | -40 B / 0 B vs phase 20 default |
| Phase 19 HW5 | 191,416 B | 4,945 B | Local baseline |
| **Phase 20 HW5, default** | **190,884 B** | **4,941 B** | **-532 B / -4 B vs phase 19** |

HW3 detailed profiling costs **492 B** by comparing phase 20 ON and OFF. The dot fix recovers **8 B Flash and 4 B SRAM**. Phase 20 HW3 retains all three speed features for a remaining **386 B Flash / 0 B static RAM** increase over the local phase 18 build. Individual OFF deltas are marginal linked differences, not independent additive component sizes; their sum need not equal the phase 18-to-20 difference.

For calibration, the user reported phase 19 HW3 **195,824/4,943 B** and HW5 **190,986/4,965 B**. Our phase 19 values differ by +408/-20 B and +430/-20 B respectively. Rebuild phase 20 with the user's existing toolchain to obtain the comparable final sizes; do not subtract the local savings from the user's old total and label it measured.

The full measurements, exact arguments, package hashes, source hashes, ELF hashes, and section data are in [speed-standalone-sd-phase20-measurements.json](speed-standalone-sd-phase20-measurements.json). `BUILD_ROOT` in its command arguments stands for the local build workspace.

## Explanation of the four SRAM bytes

Direct comparison of the **local** phase 18/19 ELF and map files shows `.data` 796 -> 800 B, with `.bss` fixed at 4,115 B and `.noinit` fixed at 8 B. The extra initialized data is `"..\0"` (3 bytes) plus one byte of end alignment. The phase 19 map records `*fill* 0x0080051f 0x1`.

```text
phase 18: gba.txt\0CHR\0PRG\0root\0
phase 19: gba.txt\0..\0CHR\0PRG\0root\0
```

No net named static-storage symbol addition was found. Phase 20 returns `.data` to 796 B by replacing the string comparison. This explains the reproduced +4 B locally; the user's original Windows ELF files were not available for direct inspection.

## Link and regression checks

- Linked HW3 `createRomFile_GBA` has seven `micros` call sites in phase 19 and phase 20 detail ON, and two in phase 20 default. These are disassembly counts, not hardware execution counts.
- The default Flash image no longer contains `path_log_us`, `mkdir_us`, `chdir_us`, `ui_us`, or `switch_other_us` fields. `before_open_us` and full elapsed reporting remain.
- `g++ -std=c++11 -O2 -Wall -Wextra -Werror -I Cart_Reader pc/test_sd_dump_directory.cpp`: **956 cases passed** (512 timed directory cases, 128 clock-free directory cases, 316 path checks).
- Python tests `test_sd_dump_timer.py` (8), `test_sd_connected_dump.py` (12), and `test_storage_restore.py` (10): **30 passed** after correcting the existing HELLO fixture initialization. No full unrelated PC suite was run.
- Independent source review found no change to error restoration, fast-UI scope, timing boundaries, or accepted paths. Existing CRLF was preserved; `git -c core.whitespace=cr-at-eol diff --check` passed.
- All final firmware source hashes match the sources used for the measured phase 20 builds.

## Adoption and next hardware check

Default options:

```cpp
OPTION_GBA_SD_SETUP_DETAIL_PROFILE 0
OPTION_GBA_SD_SETUP_DEDICATED 1
OPTION_GBA_SD_SETUP_RELATIVE_OPEN 1
OPTION_GBA_SD_SETUP_FAST_UI 1
```

Detailed profiling is opt-in. The 100 ms connected UI-wait removal is a strong retention candidate at a local marginal cost of 40 B. Dedicated metadata SPI (98 B) and relative open (214 B) remain enabled for the first lean comparison, with their separate timing contributions still unmeasured. Relative open is the largest of these marginal costs and the first candidate for another hardware A/B if further selection is needed.

Turning all three speed options off is not an exact reconstruction of phase 18: helper/wrapper/noinline changes remain. Use the actual phase 18 commit for that baseline. Detail ON restores the detailed output fields and measurement boundaries, but is not claimed to reproduce a byte-identical phase 19 firmware.

Next: build HW3/HW5 with the same toolchain and settings as the user's prior builds, then run one HW3 Rockman EXE2 physical SD dump with the same card and EXE. Record the new numbered output directory, byte count, CRC32 `98E4F096`, ROM OK, full CRC readback/restoration, fallback/miss counters, `before_open_us`, transfer/CRC times, and full elapsed. Compare preparation with **1.106588 s** and full time with **32.067784 s**. The setup log is intentionally shorter. Reduced serial logging may lower total elapsed without changing ROM/SD throughput. Repeat only if a small timing difference needs to decide a feature's adoption. Full SD CRC32 verification remains enabled.

## Candidate ledger review

Read `size-measurements/candidate-ledger.json` from `experiment/size-measurement-results` before implementation: blob `3ebd58edb3c0fdcea21100652dea5d765f5a16ea`, 1,183 entries. Related adopted candidates `r108-gba-output-path-format`, `r115-core-rom-log-start`, and `r117-gba-output-name-helper` were reviewed and retained. The implementation/test diff's stable patch ID is `9ad342b8d3ab3429cf97711be93f3582e437102c`; no identical patch was present in that ledger snapshot. This is a local check; the Actions precheck was not run and the historical ledger was not modified.

Candidate identity for any later registration: target `gba-sd-setup-profile`, functions `createRomFile_GBA`, `sdPrepareDumpDirectory`, `sdPrepareDumpDirectoryImpl`, `sdDumpCwdMatches`; description: compile out detailed setup instrumentation while retaining the three speed paths, and avoid the SRAM dotdot literal with equivalent character checks. Use the final commit containing this record as the source revision. The cumulative phase 18-to-20 comparison is not an independent candidate entry.
