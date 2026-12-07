# Standalone SD speedup (upstream port under validation)

Base: upstream master `060d8ae0`, with CRC readback comparison commit
`8afa7b56` and fixed GBA CRC mode `f8d3e118`. The comparison branches are
unchanged. The source of the GPIO/SPI kernels and eligible-layout rules is
CartReaderPC phase 41 (`8aab2c19`). No PC transport, USB protocol, PC
buffer loans, or unrelated firmware-size reductions are included.

## Configuration and scope

- `OPTION_SD_ROM_SPEEDUP=1`: faster full-file CRC32 readback, including
  optional fused SPI receive/CRC. The ordinary driver remains supported.
- `OPTION_SD_ROM_WRITE_FAST=1`: checked preallocation and native SD
  sector writer for the eligible paths.
- `OPTION_GBA_SD_CRC_MODE=0` (NORMAL, default): GBA writes with fast
  random/sequential reads and scheduled prefetch where available, then
  reads the saved file for CRC32. Mode 1 (FASTCRC) uses the outgoing
  CRC32 instead. There is no mode menu.
- `OPTION_SNES_SD_FASTCRC=1`: eligible linear LoROM/HiROM/SA-1,
  internal checksum and CRC32 during writing, with the original mirror
  weights. Other layouts retain the upstream dump/checksum path.
- `OPTION_SD_OTHER_FASTCRC=1`: ordinary GB, ordinary MD, and eligible
  SMS/GG/SG-1000 streams use outgoing CRC32, including GB's byte checksum
  and MD's big-endian checksum excluding its first 512 bytes.
- N64 retains the existing `OPTION_N64_FASTCRC` switch; its enabled path
  uses the new native sector writer.
- On HW3 with I2C OLED, compile ALL C++ translation units (including
  SdFat 2.3.0) with `-DSPI_DRIVER_SELECT=3` for overlapping SD sends,
  next-sector reads and CRC. HW5 SPI LCD remains shared. Low heap/stack
  headroom disables prefetch or the RAM table without borrowing PC RAM.
- `OPTION_SD_DB_FAST=1`: block-based local CRC database lookup and
  SNES header/checksum lookup, retaining the legacy parser and fallback
  for noncanonical records.
- `OPTION_SD_LOG_BULK=1`: phase-41 incremental log scan and exact block
  copying with the shared 512-byte SD buffer. Cache resets on reopen.
- `OPTION_SD_ROM_COMMON_SETUP=1`: phase-41 native directory setup,
  temporary dedicated SPI on eligible hardware, checked relative opens.
  GBA avoids the redundant directory traversal.
- To return to upstream SD/CRC paths, disable both SD speed switches
  and the three setup/completion options, select GBA NORMAL, remove
  the external SPI flag, and clean rebuild.

FASTCRC does not verify the entire saved file. It checks the stream
and successful SD write/sync/close, and uses the outgoing CRC for the
database. GBA still checks the saved header. Verify independent CRC32
and SHA-256 of actual SD files in hardware tests.

## Validation required

The new CI builds HW3/HW5, both drivers, both fixed GBA modes, and checks
the selected linked AVR symbols and host helper tests. The port is not
a claim of measured performance parity. Hardware timings and file-byte
comparison remain required on all six cores, including special-layout
fallbacks, GBA sequential-probe rewind and 32 MiB EEPROM padding, and
SNES mirrored sizes. The user's video comparison found the same SNES
progress-bar timing on the initial all-core port and phase 41. The
setup/completion follow-up deliberately retains all ROM transfer loops,
AVR kernels and driver code from `c9bd8bf5`. The offline UI/progress
implementation is unchanged. Re-measure initial recognition and the
interval after CRC display on hardware; no claim of equal complete-dump
timing is made.
