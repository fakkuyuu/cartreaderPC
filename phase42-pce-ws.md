# Phase 42: PCE and WonderSwan ROM dumping

Base: phase 41 selected commit `8aab2c19`. Isolated experiment, not the submitted upstream PR.

- PCE: hoist upper GPIO address updates out of the inner byte loop, preserve all 16 NOPs and the CS/RD state, use a flash bit-reversal lookup for swapped HuCARDs, avoid computing a redundant outgoing CRC in PC storage, use sparse SD progress and reuse the checked physical writer, FASTCRC and pairwise next-sector prefetch. Keep the 384 KiB discontinuity and 2.5 MiB mapper writes/segments in their original order.
- WS/WSC: read the aligned 16-bit ROM window with page-local addresses, preserve the three NOPs and CART/OE strobes, reuse directory setup, checked physical writer, FASTCRC and pairwise prefetch. Combined CRC32/byte sum preserves the WonderWitch last-two-bank rule and the excluded stored checksum. CRC32 still includes the whole ROM. Retain the BANC33 LED behavior.
- Both: original cartridge read paths remain selectable with `OPTION_PCE_ROM_FAST=0` / `OPTION_WS_ROM_FAST=0`; existing global SD switches continue to control writer, FASTCRC and prefetch. PC transport remains unchanged. Standard SPI and HW5 use non-prefetch paths. Full prefetch uses the existing external SPI driver on eligible HW3 configurations; no new hand-written fused assembly kernel is introduced in this phase.

PCE/WS are not enabled by default in the base Config.h. Enable the desired `ENABLE_PCE` / `ENABLE_WS` when building; use global `-DSPI_DRIVER_SELECT=3` for external SPI. Rebuild all translation units. Compare physical and PC ROM files against phase 41 known-good CRC32/SHA256. For PCE, test swapped and non-swapped HuCARD, TurboChip, 384 KiB and 2.5 MiB mapper variants. For WS, test ordinary, color, WonderWitch and BANC33 if available. Check SD FASTCRC on/off and external/standard SPI. Record actual dump speed, independent file hashes and completion time. No performance claim is made before hardware measurement.

Host boundary test: `g++ -std=c++11 -O2 -Wall -Wextra -Werror tests/phase42/test_pce_ws_rom_fast.cpp -o /tmp/test-phase42 && /tmp/test-phase42`.
