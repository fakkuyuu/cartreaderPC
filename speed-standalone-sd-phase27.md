# Phase 27: shared GB/MD/SMS SD write prefetch experiment

Base phase 26 f01a67dd9fa90a6c649b005926bed2fe513ccec6.
Separate experiment, skip CI, no host EXE changes.
Phase 26 Mario RPG HW3: 4194304 B, 14.464344 s total, 12.282908 s
transfer, 333.5 KiB/s, 8128 fused blocks, 0 misses, checksum 4575,
CRC 5527071E, ROM OK. Phase 25 total 25.122784 s. Phase 26
Flash/static RAM and independent saved-file SHA-256 still unreported.

## Implementation
OPTION_SD_OTHER_PREFETCH defaults to 1. Compile the new path only with
OPTION_SD_OTHER_FASTCRC=1, OPTION_SD_ROM_WRITE_FAST=1, HW3 without LCD,
ATmega2560 and SPI_DRIVER_SELECT=3. Require exact-length FAST stream,
successful preallocation, dedicated SPI and the existing heap-gap
guards (1794 before, 1280 after a temporary 512 B allocation).
HW5, PC storage, noneligible ROMs, failed allocation and the option-off
case keep the phase 26 writer/verification. No additional static
sector buffer. One shared synchronous callback context pointer.

The generic C++ pair sender starts one SPI byte, reads two bytes of
the next ROM sector using the existing cart read routines and updates
CRC32, waits, sends the second byte, updates CRC32 and checksum, waits.
Final SPDR is consumed. This avoids new machine-specific AVR bus
assembly. C++ function calls and byte CRC may cost enough cycles to
offset SPI overlap; the performance benefit must be measured, not
assumed.

The existing SdWritePrefetch exact pointer/512 B/single-hit contract
is reused. Accept the speculative CRC/sum/next buffer only after a
full successful write and exactly one callback; on a miss use the
existing block CRC kernel and re-read the next sector normally. Stop
on an incomplete write or invalid position; close/restore before
fatal diagnostics. Never prefetch outside the known output length.

- GB/GBC: retain all mapper changes in the original bank loop and
  readByte_GB GPIO, pull-ups and NOPs. Prefetch only inside the active
  bank range. Sum all outgoing bytes and keep phase 26 header-byte
  exclusion. Only phase 26 audited ordinary layouts.
- SMS/GG/SG1000: retain readByte_SMS adapter-specific GPIO and NOPs.
  Prefetch only within the active bank and 16-bit address range.
  CRC only.
- MD: factor the original ordinary readMdSdBlock_MD GPIO operation
  into a shared inline pair reader. Same control sequence, six NOPs,
  PINA/PINC order. Prefetch in byte addresses, convert to word
  address for the original bus. Sum big-endian outgoing words modulo
  65536, exclude first 512 B as before. On the new path use 512 B
  ping-pong writes instead of existing 1024 B batches. If allocation
  is unavailable, keep the 1024 B batching path and legacy sum.
  Other mappers/32X/SVP/lock-on/PC paths are unchanged.
- GBA, SNES and N64 core source and assembly are unchanged.

## Tests actually run
g++ -std=c++11 -O2 -Wall -Wextra -Werror:
pc/test_sd_rom_pair_pipeline.cpp, 60 complete streams (all three
checksum modes, 5 region lengths, 4 callback hit/miss patterns)
and 4 rejected/error cases, using exact existing SdWritePrefetch
header. Tested data ordering, output byte stream, active SPI overlap,
miss/duplicate callback fallback, bank boundaries, CRC and checksum,
MD header exclusion and failed writes. New header and test blob
SHAs match the local tested files.
Rebuilt and reran phase 26 host regression tests:
- test_gba_sd_fastcrc.cpp: 24 streamed/padded/rewound cases.
- test_sd_fastcrc_shared.cpp: 192 mapping plans, 64 full streams.
- test_sd_rom_write_scope.cpp: 37 scope cases, 64 SA-1 plans.
- test_sd_fastcrc_fused.cpp: 8 exact streams, 9 rejection cases,
  8 bank/prefetch models.
Source inspection of the new call sites and balanced preprocessor
conditionals. No AVR whole-firmware compilation, linked size
measurement, complete PC regression, or real hardware validation.
The C++ production adapter is not established by the host models.

## Build and measurements
Use the same Windows toolchain, SdFat 2.3.0, global
-DSPI_DRIVER_SELECT=3; retain phase 26 GBA FAST fixed and SNES FAST
settings. Compare HW3 with OPTION_SD_OTHER_PREFETCH=0 versus 1
and report Flash/static RAM and independent saved-file SHA-256.
In eligible GB, MD and SMS runs, expect:
  [SD ROM pipeline] enabled=1 fused_blocks=... misses=...
  [SD FASTCRC] mode=FAST readback=0 bytes=...
Check exact hashes/checksums against known good NORMAL, verify
PC and unsupported-layout regressions, and record save and total
times. Compare with the same phase 26 FAST cart, not a different
cart or ROM size. On HW5 the new prefetch path is compiled out.
Do not adopt if slower or too large; disable independently or prune.
