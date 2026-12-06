# Phase 25: share proven SD ROM setup and exact-length writes across cores

Base phase 24 d6e84828eed927f381efdd6b34072b925f2119e5. Isolated
experiment; skip CI; no PC EXE change; GBA's primary ROM path unchanged.

## User measurements before this phase

Phase 22 HW3 fixed GBA FAST: 196880 B Flash / 4941 B static RAM;
Rockman EXE2 8 MiB total 24.976016 s. Phase 24 user runs:
GBA 25.020708 s, same CRC 98E4F096; SNES Super Mario RPG SA-1 4 MiB
NORMAL 43.646232 s total / 21.570208 s transfer / CRC 5527071E,
because SA-1 was excluded from FAST; Super Mahjong Taikai 512 KiB
FAST 7.362576 s total / 4.777576 s transfer / CRC 91A6D452.
All DB matches and ROM OK. Phase 24 Flash/RAM and independent saved
file SHA-256 remain unreported.

## Common setup (OPTION_SD_ROM_COMMON_SETUP=1)

Physical SD createFolder with the exact ROM subfolder now bounds the
path and uses the existing checked SdDumpDirectory helper, with
dedicated SPI during mkdir/chdir on HW3 without LCD and SPI_DRIVER_SELECT
3; restore before UI/open. The common createFolderAndOpenFile ROM path
uses the existing native relative open and fast connected folder UI.
All cores using that helper benefit; the separate SMS, N64 and SNES
FAST open call sites also use the shared helper. Other createFolder ROM
callers get the checked directory setup; custom ROM folder/open paths
not using these helpers are not automatically migrated. SAVE/PC paths
retain their legacy operations. GBA primary setup has already been
optimized and is left intact.

## Common sequential writer (OPTION_SD_ROM_WRITE_FAST=1)

SdRomWriteScope reuses the existing checked GBA preallocation helper.
No static state or new heap buffer. Opt in at audited exact-length,
sequential ROM paths only. Require a new empty physical file and nonzero
512-byte-aligned expected length. Dedicated SPI on HW3/no LCD/driver 3;
shared SPI on HW5 or if the switch is refused. Reserve with existing
preallocatePhysicalRom; skip preserves the legacy handle, failed
allocation stops rather than continuing on a potentially mutated file.
At end check position, exact file size, checked sync/write-error/close
and restore the SPI mode before verification. A failed check is fatal.
No partial file is certified by this new scope. No change to cartridge
GPIO timing, retry protocol, mapping, file order or verification policy.

Explicit writer integrations:
- SNES ordinary LoROM/HiROM and linear SA-1 (both NORMAL and FAST).
- GB/GBC standard ROM/MBC1/2/3/5 types; other mappers stay legacy.
- MD/Genesis ordinary <=4 MiB non-SVP/non-32X/non-lock-on, exact
  multiple of 1024 B; retain existing 1 KiB batching.
- SMS/GG/SG-1000 bank sizes/counts with exact 512-byte-aligned length.
- N64 both existing CRC variants after any PC retry has returned/refused,
  using existing totalBytes. Retain N64 FASTCRC and existing RAM table.

## SNES FASTCRC expansion

OPTION_SNES_SD_FASTCRC=1 now accepts SA mapping with chips 52/53,
non-Nintendo-Power, size/bank agreement, at most 64 64-KiB banks.
Same C0-FF order as the original SA-1 ROM path. The existing
readRomBanks_SNES loop and checksum/CRC state are shared with LoROM/
HiROM. Short write returns to caller so the scope can check close
and restore SPI before reporting a fatal error. Other special layouts
still use NORMAL, including split LoROM, S-DD1, CX4, SPC7110, S-RTC,
SuperFX and ExHiROM. FAST still hashes outgoing bytes, not a full
saved-file readback.

## Tests actually executed

In container, g++ -std=c++11 -O2 -Wall -Wextra -Werror:
- pc/test_sd_rom_write_scope.cpp: 37 mocked scope cases, including skip,
  preallocation fail, existing dedicated mode, denied dedicated entry,
  length/position/close/restore errors; 64 accepted SA-1 mapping plans
  and rejected contradictory/invalid plans.
- Existing pc/test_sd_fastcrc_shared.cpp: 192 mapping plans and 64
  complete streams checked against independent CRC/checksum references.
- Existing pc/test_gba_sd_fastcrc.cpp: 24 stream/padding/rewind cases.
- New helper, SA-1 header and test blob SHAs match local tested bytes.
- Source inspection of final call sites and conditional nesting.
These are host helper/model tests, not whole firmware tests.
Full AVR toolchain and libraries are unavailable in this container;
direct GitHub git access fails DNS. No AVR build, hardware timing,
Flash/RAM measurements or complete PC regression were performed.
Do not infer that all core SD writer paths have been optimized or
that all FASTCRC modes are implemented. Separate custom file formats,
NES header offsets, banked/rewritten files, and machine-specific
prefetch/bus timing require separate source audits and measurement.

## Build and validation

For same HW3 toolchain as phase 24 use:
OPTION_GBA_SD_CRC_MODE=1, OPTION_SNES_SD_FASTCRC=1,
OPTION_SD_ROM_COMMON_SETUP=1, OPTION_SD_ROM_WRITE_FAST=1.
The new shared options default 1 in this experiment, existing CRC mode
defaults unchanged. Each shared option can be set 0 independently.
Report HW3/HW5 Flash/static RAM against phase 24 and phase 22.
Test GBA Rockman EXE2 against 24.976 s; SNES Mario RPG should now emit
[SNES SD FASTCRC] mode=FAST readback=0 bytes=4194304, CRC 5527071E,
checksum 4575; Super Mahjong Taikai CRC 91A6D452/checksum 4E38.
For audited streams expect [SD ROM write] preallocate=1 dedicated=1
on working HW3 dedicated SPI (HW5 shared). Compare SD saved-file
SHA-256 against known good NORMAL dumps. Compare NORMAL and FAST
performance with the same cartridge. No unconditional adoption
until hardware and size results are checked.
