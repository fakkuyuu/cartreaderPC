# Phase 15: CRC alignment and post-CRC diagnostics

Base d40d4ede9820cdeb7e99aeeee71e3f1605b1f785 (phase 14). Separate branch, no Actions, same EXE and global -DSPI_DRIVER_SELECT=3. Diagnostic experiment only. Phase 14 ROM/220: 17.048196 s save, 14.744084 s full CRC readback, 16384 fused blocks but zero aligned blocks; CRC32 98E4F096, ROM OK. Allocation or SPI guard reason unknown.

## New logs
[SD CRC32 alignment] status=... gap_before=... gap_after=... table_lo=... spi_code=...
- status 0 not attempted, 1 before gap <2306, 2 malloc failed, 3 after gap <1024 (released), 4 aligned allocation ready. -32768 is unmeasured; table_lo 256 means no RAM table, 0 means aligned.
- spi_code sampled on first exact 512-byte fused candidate inside active SPI transfer, not after restoring bus. Bits 0..1 SPR1:SPR0, bit 2 SPI2X; 4=F_CPU/2 (8 MHz at 16 MHz); 0=F_CPU/4; 5=F_CPU/8; 1=F_CPU/16; 6=F_CPU/32; 2 or 7=F_CPU/64; 3=F_CPU/128; 255=no candidate. First observation only, not an entire pass histogram. New core still tests divider and alignment each candidate. All existing allocation thresholds, fallback, CRC implementation, readback and writer unchanged.
[SD CRC tail us] display=... root=... lookup=... db_close_header=... arrow_display=... name_emit=... rename_finish=... total=...
- Connected physical SD successful database match only; times from immediately before CRC value emission through standaloneVerified, including existing display waits, close and optional NES header, result/name emission and rename. Unsigned micros differences; print only after final timestamp. Existing db_lookup meaning unchanged. Not PC UI rendering time.
[GBA SD log us] save=...
- Connected physical SD GBA ROM only when ENABLE_GLOBAL_LOG compiled; wraps entire save_log including early no-op if disabled. No logging behavior changed. Excludes subsequent diagnostic output, final status and button prompt, which are not part of these measured stages.
No buffer or SPI clock changes. Diagnostic code adds a byte of pipeline static state and small stack/timing overhead; sampled gap and timings can shift slightly vs phase 14. Do not relax safety margins or infer real speed gains from this diagnostic build.

## Validation
Actually ran g++ -std=c++11 -O2 -Wall -Wextra -Werror on pc/test_sd_crc_diagnostics.cpp with exact modified SdCrcAlignedTable.h and SdCrcPipeline.h: PASS 1153 cases (all allocation offsets/statuses, bounds, 8 divider codes, aligned/unaligned, pointer/count/ambiguity, capture before SPI restore and first observation preserved). Exact three tested source blob hashes matched. No Arduino AVR-GCC build, linked HW3/HW5 regression, tail integration timing or hardware test here. No change to either assembly routine. Compare ROM/220; report all new log lines, CRC32, ROM OK, and independent SHA-256. This phase determines whether to improve aligned allocation or choose a no-extra-RAM CRC kernel, and whether to optimize global log or other post-CRC stages.
