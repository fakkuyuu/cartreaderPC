# Phase 4: GBA physical SD dedicated SPI only

Base: 323742a02f4c6c408f7dc077678b8f7abd3e2594 (phase 3 SD benchmark, unchanged). Separate experiment branch; no Actions. No host/EXE changes. Phase 3 EXE remains compatible.

## Why
Real HW3 SD benchmark, same card, 4 MiB: 512 B shared 261 KiB/s; 512 B dedicated 557 KiB/s; 512 B dedicated + preallocation 585 KiB/s; 1024 B dedicated + preallocation 609 KiB/s. All six completed cases verified all bytes. 2048 B skipped for RAM. Test only dedicated mode first.

## Scope
- HW3 GBA ROM physical-SD writer only, with LCD excluded at compile time. HW3 OLED is I2C. HW4/HW5 LCD shares SPI, so their normal dump path stays unchanged. Other hardware is not enabled in this experiment.
- Works in offline manual/Auto and PC-connected SD modes through readROM_GBA. PC storage/2M paths, save files, ROM read timing, 512-byte buffer, progress, padding, CRC and database handling are unchanged.
- After opening the output ROM and starting the progress bar, remember the SPI mode, enable dedicated SPI on the already-mounted card, and keep it through close/sync. If enabling fails, retain the existing mode. Do not reinitialize or raise SPI clock. Restore shared mode after close if this dump enabled dedicated mode. If restore fails, report fatal error and reset instead of normal verification. An already-dedicated mode is left as it was.
- No preallocation, batching, new heap buffer, or persistent settings in this phase.
- Global SD log, when enabled, still uses the same SD volume during progress updates. Its activity may reduce the measured benefit.
- Scope assumes the standard HW3 hardware with no extra SPI peripheral active during the dump.

## Real hardware A/B
Build HW3 and HW5 from exact branch commit using existing Codex local toolchain. No PC EXE rebuild needed.
Use the same HW3, SD, ROM (Crash Bandicoot Advance Japan, 8 MiB), power and logging settings. Select SD storage with phase 3 EXE. Run three dumps with phase 3 firmware (shared) and phase 4 (dedicated), alternately where feasible. Record [GBA SD SPI], [SD transfer], [SD result], [SD verify us], checksum, CRC32 and SHA-256 after copying from SD. Expected CRC32 64767B34. Need dedicated=1 and restored shared; compare medians including both SD write+close and full ROM time. Phase 2 reference: 46.419960 s total, 30.373020 s write+close, 16.046940 s read+other. Idealized forecast at 557 KiB/s is 30.75 s / 266 KiB/s, not a measured result. CRC readback remains independent.
Then test true offline HW3, return to menu, save dump, second ROM, 32 MiB EEPROM padding (if available), and PC 2M regression. HW5 build/behavior should stay legacy. Verify SHA-256 for each compared ROM, do not use a CRC mismatch as a speed result.
No AVR build, EXE/full PC regression, or hardware result claimed for this new commit. Source comparison checks only.
