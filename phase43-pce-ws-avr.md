# Phase 43: PCE / WS dedicated AVR SD kernels

Base: phase 42 `d0490ac6`. Isolated speed experiment; upstream PR unchanged.

- PCE raw/swapped paths: dedicated 512-byte SPI transmit + next-sector GPIO read + IEEE CRC32 kernels, with Flash and RAM variants. CRC instructions replace the legacy access NOPs while keeping the minimum address settling interval. Swapped HuCARDs use the existing Flash bit-reversal table.
- WS: dedicated 16-bit ROM prefetch + SPI transmit + CRC32 + byte sum; preserve CART/OE, bank switching, byte order, WonderWitch checksum range, and stored checksum exclusion. No new mapper operations inside callbacks.
- Reuse the existing driver guards (HW3, no LCD, external SPI, dedicated SPI, checked reservation, live 8 MHz configuration and aligned CRC table), checked ping-pong state and RAM/PC buffer loan with existing reserve limits. Low-RAM fallback uses Flash CRC; failed hooks use normal write and CRC. HW5/standard SPI keep phase 42 fallback.
- `OPTION_PCE_WS_SD_AVR=0` restores phase 42 C++ prefetch. `OPTION_SD_FASTCRC_RAM_ALL=0` disables RAM variants. PC storage retains the phase 42 transport and reader. This phase does not introduce a 2 Mbps PC protocol.

Build the desired ENABLE_PCE / ENABLE_WS cores, with global `-DSPI_DRIVER_SELECT=3` for the HW3 optimized path (including SdFat). Clean rebuild. `-DOPTION_VERBOSE_PROFILE=1` additionally reports fused_blocks/misses. Compact log reports `[SD PCE/WS] reserved=... dedicated=... prefetch=... avr_selected=...`; selection is not proof that each hook hit.

## Verification performed

Clang AVR integrated assembler, target atmega2560, assembled the exact source for all six kernel variants. The independent executable instruction model in `pc/verify_pce_ws_sd_avr.py` passed 432 cases (72 per variant), checking CRC32, SPI byte stream, prefetched ROM bytes, WS sum, preserved registers and strobes, and minimum simulated access cycles. Minimum simulated PCE access interval: 21 cycles Flash / 18 cycles RAM; WS: 23 cycles Flash / 20 cycles RAM. This is a kernel test, not a complete firmware build, electrical test, or sustained throughput measurement.

Example: `avr-gcc -mmcu=atmega2560 -x assembler-with-cpp -c Cart_Reader/PceWsSdFastAvr.S -o PceWsSdFastAvr.o` then `python pc/verify_pce_ws_sd_avr.py PceWsSdFastAvr.o`.

Hardware acceptance: compare the same PCE Takeda Shingen 256 KiB ROM against CRC32 F022BE13 and independent SHA256 7c49fbcf800e0fc0afe3332a90c535aa39a8010b72192c92d3913bedaa2cba17. Phase 42: 3.510 s / 72.9 KiB/s SD, 5.078 s / 50.4 KiB/s PC. Check WS/WSC ordinary and WonderWitch, PCE swap/no-swap, 384 KiB and SF2 mapper variants. Record actual fused counts and speed. Target 200–300 KiB/s SD, not a measured claim. Full Arduino build, flash/RAM sizing and hardware validation remain outstanding.
