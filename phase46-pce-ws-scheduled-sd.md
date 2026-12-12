# Phase 46: PCE/WS scheduled fused SD output

Base: 22aa8f07bdbea96302c80e35483d12bee4bfad10 (phase 45). Isolated HW3 performance experiment; no host production changes and no Actions.

## Hardware reference supplied by the user

PCE Takeda Shingen (Japan), 256 KiB: SD 1.034856 s / 247.4 KiB/s; write+close 0.653884 s; other 0.380972 s. CRC32 F022BE13, 511 fused sectors, zero misses. PC 1.474 s / 173.7 KiB/s, mode 39 and full SHA256 match.

WS Turntablist - DJ Battle (Japan), 4 MiB: SD 10.602936 s / 386.3 KiB/s; write+close 9.448708 s; other 1.154228 s. 8128 fused sectors, zero misses. CRC32 0D5171F0 and internal sum 7C1D. PC 22.415 s / 182.7 KiB/s, mode 46, internal sum and DB match. SD ROM+SAVE automation succeeded.

## Changes

- PCE/WS six fused sector kernels now use the same status-only F_CPU/2 SPI schedule as SdFastCrcTightAvr.S, under the existing exact live SPCR/SPSR and dedicated physical SD gates. Preserve final SPIF poll and SPDR drain. No slower SPI mode can enter the optimized kernel via the existing driver guard. The shortest inter-byte path has over 18 cycles before SPSR read; the simulated 20-cycle completion also succeeds.
- WS advances its two-byte address with SUBI instead of two INC instructions. The zero result still detects each 256-byte boundary. Preserve native byte order, mapper state, CART/OE timings, checksums and final word exclusion.
- PCE physical HW3 ROMs <=512 KiB, with sparse panel and phase45 enabled: avoid two redundant OLED buffer transfers. The folder is already rendered before open; keep the midpoint refresh, every progress character, console flush, and log sync. The final bracket becomes visible with the immediately following CRC display. Other cores, PC storage, HW5, full-panel mode, and larger PCE ROMs retain the existing behavior.
- Existing diagnostics append scheduled=1 when the optimized AVR pipeline is selected. Confirm actual fused/missed counters; the selection indicator alone is not proof of runtime execution.
- OPTION_PCE_WS_SD_PHASE46=0 restores the phase45 kernel and panel cadence. OPTION_SD_ROM_SPARSE_PROGRESS=0 keeps the full panel refresh behavior. No changes to ROM content, CRC32 format, the PC 2 Mbps protocol, saves, or automation.

## Actual local verification

Assembled the original and modified standalone AVR assembly sources with Clang's AVR integrated assembler, target atmega2560, with the three relevant existing macros enabled. These are relocatable object files, not full Arduino firmware builds. With phase46 disabled, the assembled object is byte-for-byte identical to phase45. Both source and verifier baseline Git hashes matched phase45. The modified instruction-level simulator executed the actual machine words with simulated GPIO and SPI delays 16, 18, 20 cycles, random interrupt stalls, multiple addresses, source patterns, CRC seeds, and RAM/Flash base addresses. All 648 cases passed. It also checked ABI, source/destination canaries, every transmitted and prefetched byte, the final SPI drain, CRC32 and WS sum.

| Kernel | Phase45 cycles/512B | Phase46 cycles/512B | Saved | Minimum access cycles (simulation) |
|---|---:|---:|---:|---:|
| PCE raw Flash | 16324 | 15302 | 1022 | 21 |
| PCE raw RAM | 14788 | 13766 | 1022 | 18 |
| PCE swapped Flash | 19396 | 18374 | 1022 | 21 |
| PCE swapped RAM | 17860 | 16838 | 1022 | 18 |
| WS Flash | 18127 | 16849 | 1278 | 23 |
| WS RAM | 16591 | 15313 | 1278 | 20 |

Cycle comparison: identical inputs, no simulated IRQ stalls, simulated 20-cycle SPI completion. Min access from randomized runs. The minimum consecutive SPI writes were 26 cycles for PCE raw RAM and 24 cycles for WS RAM. Actual ROM electrical timing and SD busy time require hardware testing.

C++11 panel-policy test: 192 conditions and midpoint check passed. These are helper and assembly tests, not a full firmware link, full regression suite, or real-device measurement. Local Arduino CLI/avr-gcc are unavailable; no complete HEX or EXE was generated. Existing EXE from phase45 is compatible. Retest all relevant hardware before adopting.

## Estimated effect and retest

At 16 MHz and the observed fused counts: PCE saves approximately 32.6 ms in the kernel (511 x 1022 / 16 MHz), plus two avoided OLED transfers (roughly 120 ms in the reference logs, not directly isolated). Estimate about 0.88 s / 290 KiB/s for the reference PCE cart, not a measured result. WS saves approximately 649 ms (8128 x 1278 / 16 MHz), giving an illustrative 9.95 s / 412 KiB/s if other timings stay unchanged. The 300/450 KiB/s goals are not guaranteed; measure first.

Rebuild HW3 with the same enabled cores and global SPI_DRIVER_SELECT=3, OPTION_VERBOSE_PROFILE=1. Keep the phase45 EXE. Check scheduled=1, fused_blocks, misses, [SD transfer], CRC32, DB and WS internal sum. Compare independent hashes, test normal and special PCE mapping as well as WS/WSC and standalone ROM+SAVE. Keep the previous branch intact for A/B.
