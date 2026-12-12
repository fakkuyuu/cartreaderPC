# Phase 45: PCE/WS physical SD setup and common PC 2M timing

Base: d30e1b7e38aa094d2a504bb2a2c0b4dfd949ab73 (phase 44 recovery). Isolated experiment, no Actions; do not change phase 44, master, the submitted upstream PR, or the HW/module selection in Config.h.

## Measured reason for this change

Phase 44, HW3, Takeda Shingen (Japan), 262144 bytes:
- SD: 1.587188 s, 161.3 KiB/s; write+close 0.653460 s; read+other 0.933728 s. Dedicated SPI, preallocate, RAM CRC32, 511 fused sectors, no misses.
- PC: mode 39, Validated 1.466 s = 174.6 KiB/s, 56 short frames repaired, no retransmitted blocks. CRC32 F022BE13, SHA-256 7c49fbcf800e0fc0afe3332a90c535aa39a8010b72192c92d3913bedaa2cba17. Transfer complete incorrectly showed 0.266 s / 962.4 KiB/s because timing began at the first deferred file write.
- PCE size detection calls pin_read_write_PCE(), which resets for 200 + 200 ms. read_rom_PCE() redundantly calls it again after opening the output. Both delays currently contribute to actual operation time; the second is inside the measured SD interval.

## Changes

- For physical SD on HW3, no LCD, external SPI driver 3, skip only the second PCE reset after ordinary automatically sized HuCARD/TurboChip read-only detection, and only when all relevant GPIO direction/control and pull-up registers match the expected initialized state. Forced sizes, SFII, Flash, other hardware, PC transport, or changed register state keep the old reset. Preserve the first reset and all cartridge access timing; do not simply move the reset outside the measurement. With verbose profiling, `[PCE SD init] reused=1 setup_us=...` is printed after the tracked file is closed.
- Physical SD PCE/WS HW3: preserve all progress characters, console/log output and final panel update. For ROMs up to 512 KiB, initial/midpoint/final physical redraws; larger ROMs use existing four-step sparse cadence. Extend that cadence to standalone SD on these cores, and use it for WS's bank-end ROM progress. Other cores, PC storage and HW5 retain their old policy. No changes to the fused CRC kernels, mapper reads, ROM content, verification or checksum.
- Shared host timing: start the write-progress clock from the pre-baud-switch time only after the raw-ready acknowledgement has succeeded; save the actual receive_dump elapsed time only after successful validation, final handoff and baud restoration. Transfer complete uses that interval, not the deferred first write or later file close. N64 no-ready fallback and ordinary PC writes keep their established timing. Existing protocol/CRC/native receive unchanged. Rebuild EXE to get the display fix; the new firmware alone does not correct an old EXE's display.
- A/B switch: OPTION_PCE_WS_SD_PHASE45=0 restores phase 44 firmware SD behavior. OPTION_SD_ROM_SPARSE_PROGRESS=0 retains full physical panel refresh. Both defaults remain 1.

## Verification

Executed locally: Python transfer timing helper tests (5/5 PASS, single-window 174.6 KiB/s, multi-window, failed write, fallback, floor); C++11 PCE bus-state and progress helpers (8 eligible sizes, forced and excluded cases, 64 individual register-bit checks and 210 progress jumps PASS). The exact tested helper/test blobs are hash-verified before commit. Added an end-to-end host regression using existing ScriptedWire and real Storage; full PC suite and full AVR firmware build are not executed here (local AVR GCC/Arduino toolchain unavailable, no Actions). No new HEX/EXE built; real-device validation pending. Phase 44's hardware success does not prove phase 45.

## Hardware retest

Use HW3 with the same cart, SD card, CRC settings and external SPI driver. Log all SD transfer, init, FASTCRC and DB lines. Check CRC32 F022BE13 and SHA-256 independently. In the same condition, removal of 400 ms alone would change the reference 1.587 s to about 1.187 s (216 KiB/s); further reduction of panel refreshes is possible but not a measured result. Check ordinary and special cards separately, forced size fallback, WS/WSC and both SD attachment states. For PC mode, use rebuilt EXE, verify Transfer complete and Validated agree and CRC/SHA match, including single-window and multi-window ROMs. Record actual throughput before adopting the experiment.
