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
