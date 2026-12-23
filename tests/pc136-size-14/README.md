# PC136 HW3 size trial 14

- Branch `experiment/pc136-size-14`, base `3b164552` (same firmware as
  `7ad2fe01`), candidate `5bf7cba352954ec440b80e3ac9b8aa9084946f7f`. PC tool remains PC136.
- One isolated change to the fixed-frequency Si5351 path. The default HW3
  configuration uses 25 MHz XO, 800 MHz PLL and zero correction. Enabling
  calibration or reading a correction from file retains the full driver.
  The clock rates, order, delays and transfer loops at the callers are unchanged.
- The same HW3 bootloader must be kept. Only a load image ending at or before
  **0x3C000 exclusive (245760 bytes)** is eligible for hardware upload.
  An improved size measurement can pass with a negative margin. Such a build
  is strictly measurement-only. Do not use the IDE maximum as the HW3 limit.
  Treat changed protected instructions, a failed regression, or RAM growth
  as blocking integration.
- R13 fast14/on was 253766 bytes Flash and 5218 bytes RAM. Measure standard6
  and fast14 with ENABLE_FLASH off and on with the same Portable toolchain.
  The CI summary and result.json report size and signed HW3 loader margin.
- To reproduce the host check, pass the directory containing Etherkit 2.2.0
  si5351.cpp to `python tests/pc136-size-14/check-clock.py`. The test compares
  Wire traffic, not physical clock timing. Before hardware use verify the
  actual upload, SNES SA-1 unlock, N64 EEPROM read, SFM/SV recognition and
  SD/PC transfer rates on a device. No flash erase or write test is needed.

## Results (23 December 2026)

[Four Portable measurements and regressions](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51210258284)
and [HW3/HW5 CI](https://github.com/fakkuyuu/cartreaderPC/actions/runs/51210258347)
passed on `b70a58b45ff543129399bd31bfc171c0d8b4dc7f`. [Results including guard details](results.json).

| HW3 profile | ENABLE_FLASH | R13 Flash | R14 Flash | Delta | R13 RAM | R14 RAM | Delta | Loader margin |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| standard6 | off | 189152 | 183878 | -5274 | 4846 | 4713 | -133 | 61882 |
| standard6 | on | 217476 | 212022 | -5454 | 5042 | 4909 | -133 | 33738 |
| fast14 | off | 219894 | 214478 | -5416 | 5023 | 4890 | -133 | 31282 |
| fast14 | on | 253766 | 248358 | -5408 | 5218 | 5085 | -133 | -2598 |

Use `5bf7cba3` as the next size-experiment firmware baseline. This change
saves 5408 bytes on fast14/on, primarily by removing common clock arithmetic.
The cost of ENABLE_FLASH alone rose 8 bytes (33872 to 33880). **The combined
image still exceeds the existing loader limit by 2598 bytes. Do not upload it.**

All four protected-code comparisons passed (24 PC functions, one prefetch
helper and 12 or 18 SD kernels). The bundled library comparison matched 705718
Wire events in 256 scenarios. The existing cartridge, formatter and SD path
tests and 348 PC regression tests passed. No physical upload, clock measurement
or throughput test has been performed. No change to the PC136 companion or bootloader.
