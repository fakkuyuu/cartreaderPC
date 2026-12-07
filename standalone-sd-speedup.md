# Standalone SD speedup (upstream port under validation)

Base: upstream master `060d8ae0`, with CRC readback comparison commit
`8afa7b56` and fixed GBA CRC mode `f8d3e118`. The comparison branches are
unchanged. The source of the GPIO/SPI kernels and eligible-layout rules is
CartReaderPC phase 41 (`8aab2c19`). No PC transport, USB protocol, PC
buffer loans, or unrelated firmware-size reductions are included.

## Supported console cores

All six core families below are included in this port; the fast ROM path
is conditional on the existing cartridge/layout rules. This is not a
claim that every mapper, cartridge or hardware configuration has been
tested.

| Core | Accelerated ROM/SD path | CRC behavior |
| --- | --- | --- |
| Game Boy / Game Boy Color (GB/GBC) | Eligible ordinary mappers, native sector writes and optional next-sector prefetch | Outgoing CRC32 and original byte checksum |
| Game Boy Advance (GBA) | Native sector writes, faster GPIO reads and eligible sequential-read/prefetch path | NORMAL: full-file CRC32 readback; FASTCRC: outgoing CRC32 |
| Super Nintendo / Super Famicom (SNES/SFC) | Eligible linear LoROM, HiROM and SA-1 paths; original mirroring weights preserved | Outgoing CRC32 and original internal checksum |
| Mega Drive / Genesis (MD) | Eligible ordinary linear ROM path with native sector writes and optional prefetch | Outgoing CRC32 and original big-endian checksum excluding the first 512 bytes |
| Nintendo 64 (N64) | Existing FASTCRC path with native sector writes and optional prefetch | Outgoing CRC32 using the existing FASTCRC option |
| Master System / Game Gear / SG-1000 (SMS/GG/SG-1000) | Eligible aligned banked ROM streams with native sector writes | Outgoing CRC32 |

Unsupported layouts keep their original paths. Shared SD database lookup,
directory setup and logging improvements are separate from the per-core
ROM transfer paths. This port does not add new cartridge-core support.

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

## Building standard and external SPI variants

Select the actual hardware/display configuration in
`Cart_Reader/Config.h` and use the upstream Arduino Mega 2560 build
dependencies, including SdFat 2.3.0 as pinned in the validation workflow.

Standard SPI (no external-driver flag):

```sh
arduino-cli compile --fqbn arduino:avr:mega --clean Cart_Reader
```

External (fast) SPI:

```sh
arduino-cli compile --fqbn arduino:avr:mega --clean \
  --build-property "compiler.cpp.extra_flags=-DSPI_DRIVER_SELECT=3" \
  --build-property "compiler.S.extra_flags=-DSPI_DRIVER_SELECT=3" \
  Cart_Reader
```

Apply the external-driver flag globally, including the SdFat library,
not only to the sketch. Clean rebuild when changing driver selection.
Flashing an already-built HEX does not require any special upload
setting. No SD module rewiring or SPI clock increase is needed.

The full overlapping next-sector/SD-write kernels are gated to HW3 with
no SPI LCD (`HW3 && !ENABLE_LCD`), ATmega2560 and the external driver.
HW5's SPI LCD remains shared. Standard SPI still supports the shared
CRC, native writer and eligible FASTCRC paths, but not the overlapping
external-driver kernels. Do not promise the same speed on HW5 or with
standard SPI.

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

## Review and hardware sign-off

The firmware validation matrix is HW3/HW5 x standard/external SPI x
GBA NORMAL/FASTCRC (eight builds), plus host helper tests. The
[standalone SD validation run](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47830206628)
and [regular CI](https://github.com/fakkuyuu/cartreaderPC/actions/runs/47830206679)
passed for `c82cf5ca`, including the regression fix for the native
SdFat log destination following a CRC database match.

A hardware report on the port confirmed five systems could dump ROMs
without an observed speed problem; the exact five ROMs, driver mode
and independent file digests were not recorded in this report.
Standard SPI was reported to be visibly slower during dumping than
external SPI; the magnitude has not been measured in a controlled
comparison. Do not treat these observations as completed six-core or
HW5 sign-off.

Record results for each core separately (GB/GBC, GBA, SNES/SFC,
MD/Genesis, N64, SMS/GG/SG-1000):

- Actual HW/display, firmware commit, SPI driver, CRC mode, SD card,
  cartridge and ROM size.
- Unmodified upstream and optimized dump times, including ROM write
  time and total time through CRC/database lookup and log completion.
- File length, CRC32 and SHA-256 of the actual SD file, compared with
  a known-good upstream dump.
- Special-layout fallback, repeated saves, matched/unmatched database
  entries, and the final TXT log in the correct ROM directory.
- For HW5, also verify the shared SPI display remains functional.

The submission is ready for draft review, not a claim of completed
hardware validation. Keep PC transport and unrelated size experiments
out of the upstream change.
