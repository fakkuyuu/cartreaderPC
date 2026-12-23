# PC136 size trial 16

23 December 2026 · `experiment/pc136-size-16` · PC companion PC136

Base `14d0e780` contains R15 firmware `706a93f3`.
Selected firmware `d56356607bf28291fa4e1f3a677247ae05281b17` and measurement commit
`66b5ed239dd92e7ddf9f96dfb61801ded761edfe` have identical Cart_Reader trees.
No change to Config.h, the PC application or the bootloader.

## Paired measurements in bytes

| Board | Systems | ENABLE_FLASH | R15 | First trial | Selected R16 | vs R15 | Static RAM | Margin to 245760 |
|---|---|---|---:|---:|---:|---:|---:|---:|
| HW3 | standard6 | off | 180648 | 179250 | 179196 | -1452 | 4480 | 66564 |
| HW3 | standard6 | on | 208926 | 207592 | 207254 | -1672 | 4676 | 38506 |
| HW3 | fast14 | off | 211400 | 210222 | 209880 | -1520 | 4655 | 35880 |
| HW3 | fast14 | on | 245278 | 243930 | 243592 | -1686 | 4852 | 2168 |
| HW5 | fast14 | off | 207366 | 206774 | 206440 | -926 | 5035 | 39320 |
| HW5 | fast14 | on | 241268 | 240508 | 240178 | -1090 | 5230 | 5582 |

Static RAM was unchanged in every profile. The 245760-byte limit is the
observed boundary for the existing HW3 loader. HW5 margins use the same
reference for comparison. The size includes initialized data at its Flash
load address. Both HW3 fast14 reference images match the original R15
builds byte for byte.

[Initial trial](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51234772556)
· [Selected measurements and regressions](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51235570353)
· [PC and Arduino CI](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51235570357)
· [Job IDs, firmware images and instruction checks](results.json)

## Changes

- Reuse the existing 196-row iNES table for compact PRG and CHR jump tables.
  The lookup runs before the mapper-specific loops. Case bodies retain
  the original mapper ID. The chip-level addressing, ROM read loops and SD
  and PC transport code are unchanged.
- Open NES chip dumps and saves directly on the destination file handle.
  Previously the single-chip path checked a local filename but opened the
  unrelated global fileName. PRG and CHR now use the name that passed
  the existence check, with the original order (plain, then .00 to .98).
  A save folder collision cannot accept an unrelated open handle.
- On Mega 2560 HW3, the eight status colors set only PB6/PB5/PB4 and
  disconnect the corresponding PWM outputs. Other GPIO bits, PC color
  messages and the HW5 NeoPixel implementation are preserved.

## PRG dispatch review

The combined PRG and CHR jump tables in HW3 fast14 went from 1340 to
774 bytes. The first R16 build also introduced extra stack accesses in
readPRG. Separating mapper dispatch from setup and teardown saved another
342 bytes with ENABLE_FLASH off and 338 with it on in the complete images.
The extra stack accesses remain in the generated mapper code. The final
HW3 build has 314 LDD and 169 STD instructions using Y offsets across
readPRG and its new dispatcher, compared with 2 and 6 in the R15 function.
These are static instruction counts across all branches. They do not give
a per-dump timing. Physical NES throughput has not been measured.

The incremental ENABLE_FLASH cost in HW3 fast14 went from 33878 to
33712 bytes. The other 1520 bytes of the 1686-byte total reduction were
already present with ENABLE_FLASH off.

## Checks and hardware status

- Run `python tests/pc136-size-16/check.py 14d0e780` with a complete history.
  The host test compares all 65536 possible mapper IDs, checks the original
  case bodies, 65536 simulated LED states and 202 chip filename selections.
- The Portable AVR GCC 15.2 runs checked the R15 baselines and compared
  protected code for 24 PC functions and one prefetch helper per build.
  HW3 also checks 12 or 18 SD kernels. HW5 uses the shared SPI path.
  PC regression, cartridge traces, text formatting, SD paths, Si5351 and
  OLED comparisons passed.
- HW3 fast14 HEX files use the ELF .text and .data load addresses without
  EEPROM or bootloader. Record checksums, complete decoded bytes and page
  boundaries were verified. See results.json for the matching SHA-256 values.
- No device was flashed. On hardware check LED colors and PC messages,
  NES combined and separate PRG/CHR reads, a repeated dump in the same
  directory, and save reads to PC and SD. Check CRCs and throughput before
  integration. Cartridge writes and erase operations are unnecessary.
