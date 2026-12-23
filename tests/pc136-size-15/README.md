# PC136 HW3 size trial 15

23 December 2026 · `experiment/pc136-size-15` · PC companion PC136

Base `66a3fd53` carries the R14 firmware `5bf7cba3`. The candidate is
`706a93f3e955c583f1d962480a1a7ef53a2d247c`. The measurement and CI commit
`fa6c7c8c19198bcac1002c2b09b1c532830b5528` has identical firmware.
[Four paired Portable measurements and regressions](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51216050502)
and [HW3/HW5 CI and PC tests](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51216050759)
passed. See [results.json](results.json) for job IDs and linked-code checks.

## Results in bytes

| HW3 profile | ENABLE_FLASH | R14 Flash | R15 Flash | Delta | R14 RAM | R15 RAM | Delta | Loader margin |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| standard6 | off | 183878 | 180648 | -3230 | 4713 | 4480 | -233 | 65112 |
| standard6 | on | 212022 | 208926 | -3096 | 4909 | 4676 | -233 | 36834 |
| fast14 | off | 214478 | 211400 | -3078 | 4890 | 4655 | -235 | 34360 |
| fast14 | on | 248358 | 245278 | -3080 | 5085 | 4852 | -233 | 482 |

The 14-system image with ENABLE_FLASH fits the existing HW3 bootloader
limit of **245760 bytes (0x3C000 exclusive)**. Its last byte is 0x3BE1D.
Rounding up to a 256-byte page ends at 0x3BF00 exclusive. Recheck the
final load image before using different options or a different toolchain.
The incremental cost of ENABLE_FLASH on fast14 changed from 33880 to
33878 bytes. Almost all savings come from common display code.

## Change and coverage

- On HW3 with the normal SSD1306 128x64 OLED, use a single 1024-byte
  framebuffer, the original U8g2 haxrcorp4089_tr font, opaque ASCII text
  and the horizontal lines and boxes used by the menus. Keep the PC badge.
  HW3 with ENABLE_CONTROLLERTEST and other boards retain the general
  U8g2 implementation. Future UI code using diagonal lines, non-ASCII
  fonts or XOR drawing must extend the driver or use that fallback.
- The default published Config.h did not change. The matrix sets HW3
  in a temporary copy and adds NGP, MSX, PCE, SFM, SV, ST, VBOY and WS
  for fast14. The on builds enable ENABLE_FLASH. Separate FLASH8 and
  FLASH16 modules stay at their previous defaults.
- On fast14/on, .text shrank from 247384 to 244422 bytes and initialized
  .data from 974 to 856. The 935-byte font is byte-identical. Both
  fast14 baselines match their original R14 load images byte for byte.
- Host comparison with the Portable U8g2 sources passed 389120 glyph and
  cursor cases, 128 horizontal lines, box checks and 9 bus traces including
  startup, clearing and PC connect/disconnect. Reproduce with
  `python tests/pc136-size-15/check-oled.py <U8g2/src/clib> <extracted-fast14-on-artifact>`.
  The font is extracted from the reference ELF load image.
- The four linked-code guards passed for 24 PC functions, one prefetch helper
  and 12 or 18 SD kernels. The prior Si5351 comparison passed 705718 Wire
  events across 256 scenarios. Cartridge traces, 394566 formatting comparisons,
  33792 SD path calls and 348 PC tests also passed.

## Hardware status

No upload or physical device tests have been performed. The test Intel HEX
was exported from the measured fast14/on ELF without EEPROM. The record
checksums, addresses and decoded bytes were verified against the complete
load image. SHA-256 digests are in results.json.

On HW3, verify USB upload, OLED startup, selection markers, scrolling text
and PC badge transitions. Check SNES SA-1 unlock, N64 EEPROM reads,
SFM/SV recognition and SD/PC read speed with the PC136 companion.
No cartridge erase or programming is required for these checks.
