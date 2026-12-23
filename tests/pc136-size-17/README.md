# PC136 size trial 17

23 December 2026 · `experiment/pc136-size-17` · PC companion PC136

The base is `114e863c70740db10accc3e9bde4e1f427430f1b` with R16 firmware `d5635660`.
The selected firmware is `699cb790a120f40552850edb69837864d507d955`. The
[measurement commit](https://github.com/fakkuyuu/cartreaderPC/commit/95bad7ec2dd5e3074ec9c3d078152d1b46ee25fa)
has the same Cart_Reader tree. Config.h, PC software, bootloader, console
selection and global compiler flags are unchanged.

## Results in bytes

| Board | Profile | ENABLE_FLASH | R16 | R17 | Change | Static RAM, both | Margin to 245760 |
|---|---|---|---:|---:|---:|---:|---:|
| HW3 | standard6 | off | 179196 | 178162 | -1034 | 4480 | 67598 |
| HW3 | standard6 | on | 207254 | 206212 | -1042 | 4676 | 39548 |
| HW3 | fast14 | off | 209880 | 208834 | -1046 | 4655 | 36926 |
| HW3 | fast14 | on | 243592 | 242550 | -1042 | 4852 | 3210 |
| HW5 | fast14 | off | 206440 | 205402 | -1038 | 5035 | 40358 |
| HW5 | fast14 | on | 240178 | 239136 | -1042 | 5230 | 6624 |

The boundary is exclusive and applies to the existing HW3 USB loader.
HW5 uses the same reference here for comparison. HW3 fast14 with Flash
writing ends at 242550, or 242688 when rounded up to a full 256-byte page.
Its ENABLE_FLASH increment changed from 33712 to 33716 bytes.

## NES PRG dispatch

[Diagnostic builds](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51239529171)
compared 12 variants on temporary HW3 fast14 copies with ENABLE_FLASH on.
Only `dispatchPrg_NES` receives `optimize("no-move-loop-invariants")`.
With Portable AVR GCC 15.2 the bank counters stay in registers. The source
for all case bodies, data reads and writes remains identical. The dispatcher
shrinks by 1034 bytes. Whole firmware deltas also include link layout effects.

| Function | Code bytes R16 → R17 | LDD Y+ R16 → R17 | STD Y+ R16 → R17 |
|---|---:|---:|---:|
| dispatchPrg_NES | 5682 → 4648 | 310 → 0 | 166 → 0 |
| readPRG | 166 → 166 | 4 → 4 | 3 → 3 |
| Combined | 5848 → 4814 | 314 → 4 | 169 → 3 |

These are static instruction counts across the whole switch. They exclude
register saves at function entry and restores on return. In the HW3 fast14
MMC3 loop, four Y-offset loads per 8 KiB bank disappear. Mapper 45 also
loses Y-offset accesses around 512-byte blocks. A local instruction-level
check followed the linked switch with external calls stubbed, across ten
mapper/size cases for IDs 1, 4, 45 and 206 on each build pair. Calls and
argument sequences agreed. This check does not measure elapsed time.

## Verification

- [Six paired builds and traces](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51240065735)
  and [PC regression and Arduino CI](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51240065703)
  passed. PC tests reported 348 tests including two skips.
- The candidate precheck accepted one new patch. The ledger contains one
  historical entry with unavailable identity. No historical records were edited.
- Each rebuilt R16 load image matched the previously recorded SHA-256 and
  local R16 bytes. All pairs passed the linked checks for ten NES helpers,
  24 PC functions and the GBA prefetch helper. HW3 also checks 12 or 18
  dedicated SD kernels. HW5 uses the shared SPI implementation.
- The host checks covered 65536 mapper IDs, 65536 LED states, 202 filename
  choices, cartridge traces, text and SD paths. Bundled Si5351 and U8g2
  comparisons passed on HW3.
- [Machine-readable measurements](results.json) include job IDs, static
  counts, binary and HEX digests. Both HW3 fast14 HEX files were decoded
  and checked against ELF load addresses and the complete program bytes.
  Neither image includes a bootloader or EEPROM.
- No physical tests were performed. Before integration, compare a repeated
  NES read on PC and SD for CRC and elapsed time, preferably with MMC3
  and mapper 45 if available. No cartridge erase or programming is needed.
