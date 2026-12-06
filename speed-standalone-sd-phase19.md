# Phase 19: faster GBA physical SD folder setup

Base c86ce87812f8f8924bdb90b7443e72808f07f29b (phase 18). Separate experimental branch; skip CI; same EXE, SdFat 2.3.0, global -DSPI_DRIVER_SELECT=3. ROM/226 baseline: 16.082056 s save (509.4 KiB/s), CRC 13.957068 s, full elapsed 32.281052 s, before_open_us=1332996, AVR3 early_poll_blocks=0. User reported 194866 B flash, 4939 B static RAM. No change to AVR3, CRC, ROM probe/padding, prefetch, or verification policy. Focus on setup instead of the inactive early poll path.

## Changes
- On HW3 without hardware SPI LCD and with external driver, scope dedicated SPI to mkdir/exists/chdir. No display transfer during this scope; restore original mode before UI/open, including failed directory operations. If enabling dedicated mode fails, retain the existing shared path; if restoration fails, fatal error. No clock changes, no raw writes, no bypass of SdFat, no changes to parent creation or existing-directory acceptance. SdFat 2.3.0 source reviewed: setDedicatedSpi calls syncDevice before mode change; FatFile/ExFatFile addDirCluster reserve and zero cluster sectors, making directory creation a plausible speed target. Actual gain depends on card and cluster size.
- Physical GBA ROM creation only: after successful checked chdir and unchanged saving-folder UI/EEPROM sequence, use native relative open (same O_RDWR | O_CREAT flags and sdHostFileOpened tracking), avoiding repeated full root traversal. Verify tracked directory exactly matches intended folder, reject non-leaf path, dot/dotdot and oversized path; fail closed on mismatch/open failure. Verified SdFat 2.3.0 FsBaseFile::open(FsVolume*, path, flags) dispatches FatFile/ExFatFile::open(volume,path) to actual volume cwd for a relative name. Other relative file opens, database routing, other cores and PC storage unchanged. No new global buffer or static counter.
- Connected physical SD GBA only: reuse phase 17 updateSdVerifyDisplay for saving-folder display; same OLED refresh, PC flush, log flush, EEPROM update, no legacy 100 ms serial wait when OPTION_SD_VERIFY_NO_SERIAL_DELAY=1 and ENABLE_SERIAL. Offline and PC storage keep existing pacing. A/B OPTION_GBA_SD_SETUP_DEDICATED=0, OPTION_GBA_SD_SETUP_RELATIVE_OPEN=0, OPTION_GBA_SD_SETUP_FAST_UI=0 restore individual behaviors.
- Keep previous before_open_us boundary; add path_log_us (filename/path/EEPROM read/dump-start timestamp), mkdir_us (mkdir plus exists fallback), chdir_us, ui_us (display + EEPROM update), switch_other_us (mode-switch and other overhead), dedicated. Sum is before_open_us. Print before opening ROM to keep SD transfer interval uncontaminated by added diagnostic output. Stage/total unchanged; longer log line affects full elapsed a little. createRomFile_GBA noinline keeps extra locals out of main writer frame.

## Validation
Actually executed g++ -std=c++11 -O2 -Wall -Wextra -Werror pc/test_sd_dump_directory.cpp: 512 directory state/mode/restore/time-wrap cases and 313 path checks passed. Compared exact hashes of the tested header and test before committing. Mock tests do not emulate SdFat on a real card or compile full firmware. No full Arduino build, Flash/RAM delta, hardware test or PC regression in this environment. Tested helper fallback and restore semantics; native relative-open integration reviewed against SdFat 2.3.0 APIs, not hardware-validated. Setup speed is not yet measured. Even if setup becomes faster, the saved ROM and full readback must match independently.

## Hardware test
Same HW3/card/EXE/ROM. Confirm expected folder and named .gba/.txt companion in it, unchanged CRC32 98E4F096 and independent SHA-256, ROM OK, fused/aligned blocks 16384, restore=1, no probe fallback/prefetch miss. Report full [GBA SD setup] line and existing timing/CRC/logs. Repeat on a fresh folder and many-entry folder; test FAT32/exFAT, existing directory, offline HW3, HW5, PC storage and 32 MiB EEPROM padding before adoption.

## Local AVR build size (2026-12-06 JST)

Compared phase 18 `c86ce87812f8f8924bdb90b7443e72808f07f29b` with phase 19 `82ddbccc6c8df5dd36b9a7f36e672f642d3c7290` using the same Arduino Mega 2560 Portable V15.5 build setup, AVR GCC 15.2, SdFat 2.3.0 and `-DSPI_DRIVER_SELECT=3` for the sketch and SdFat. The table lists whole-firmware size as reported by the Arduino builder. Static RAM is global storage measured at link time.

| Hardware | Phase 18 Flash | Phase 19 Flash | Flash delta | Phase 18 static RAM | Phase 19 static RAM | RAM delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| HW3 | 194,866 B | 195,824 B | +958 B | 4,939 B | 4,943 B | +4 B |
| HW5 | 190,120 B | 190,986 B | +866 B | 4,961 B | 4,965 B | +4 B |

Both full AVR builds and all 825 local host cases passed. The HW3 image was uploaded with readback verification skipped. Use the phase 19 hardware timings and ROM verification together with these size deltas to decide adoption.
