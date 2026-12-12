# Phase 10: overlap physical SD transmit with next GBA ROM read

Base adc30fa88d6869da5d0f68a4780f87345d163238. Separate experiment, no Actions, same EXE and global -DSPI_DRIVER_SELECT=3 build flags as phases 8/9. HW3 without LCD only, dedicated physical SD, sequential reads enabled. OPTION_GBA_SD_WRITE_PREFETCH=0 is phase 9 A/B.

## Implementation
Use two 512-byte buffers, one existing sdBuffer and one temporary heap buffer. Require sampled free gap >=1794 before allocation and >=1280 afterwards, otherwise retain phase 9. Arm exactly one direct 512-byte send for the source pointer of the current file write. During each first SPI byte, fetch one word from the next sequential ROM sector, and during the second byte store the word and retain explicit RD-high delay. Keep SPI wait on every byte and release cartridge CS at the end. Metadata/cached or ambiguous repeated sends do not produce an accepted candidate. Accept only after complete successful file write. Verify every prefetched block with existing phase 9 probes before writing; on mismatch rewind and rewrite using original random reads. Free the temporary buffer before 32 MiB padding, close, or full CRC readback. No changes to CRC, SD clock, or PC transport. The sample checks are not a guarantee of unsampled ROM data correctness.

## Tests
Host g++ -std=c++11 -O2 -Wall -Wextra -Werror -I Cart_Reader pc/test_sd_write_prefetch.cpp passed 1408 mock cases (SPI/word order, exact source, destination guards, scope, incomplete writes, repeated sends, 128 KiB boundary). Header/test git blob SHA verified against local compiled files. These are a bus model and portable gating tests, not actual AVR GPIO timing, SdFat integration or hardware. Full HW3/HW5 build, actual linked instruction review and physical tests remain required.

## Hardware
Baseline ROM/211: 24.822600 s total, 13.261780 s write+close, 330.0 KiB/s, 14.723436 s CRC readback, expected CRC32 98E4F096. Expect [GBA SD write prefetch] enabled=1 blocks near 16383 misses near 0, [GBA SD seq] blocks=16384 full_probes=131 fallback=0, FUSED CRC and ROM OK. Compare total transfer time, not write/read split (overlapped ROM work is now counted inside write time). Run three repetitions and independent SHA-256 against random dump; test repros and 32 MiB padding. If no gain or mismatch disable the option. Actual speed unmeasured.
