# GBA short-header HW3 analysis

- Firmware source: `9d7feeef1d5a936b3a833095ddffb6d04bd3798d` (`experiment/speed-r128-gba-inline-crc32-512-short-header`).
- Baseline: [d6d58654 HW3](../d6d58654-hw3/README.md). Same Portable V15.5 build settings.
- C compiler: avr-gcc.exe (GCC) 15.2.0
- Disassembler: GNU objdump (GNU Binutils) 2.45
- Flash: **200,498 / 253,952 B** (`.text` 199,560 B + `.data` 938 B), **+486 B** versus baseline.
- Static RAM: **5,018 / 8,192 B** (`.data` 938 B + `.bss` 4,072 B + `.noinit` 8 B), **0 B** versus baseline.
- ELF SHA-256: `5b3d5efb87719dac040063904d224e9be0d99e0f27c612cdc393c74e496e5696`
- HEX SHA-256: `402fa648a9afb6f823971698f785c0d122800803d6c01cf45a4b9a12dcdef78c`

`avr-objdump-d-S.txt` contains the complete `avr-objdump -d -S` output. All 79,672 instruction lines match `avr-objdump -d` on the same ELF. The disassembler reported 5 DWARF diagnostics, so source annotations can be incomplete.

```text
Cart_Reader.ino.elf  :
section                       size      addr
.data                          938   8389120
.text                       199560         0
.bss                          4072   8390058
.noinit                          8   8394130
.comment                        18         0
.note.gnu.avr.deviceinfo        64         0
.debug_aranges                1080         0
.debug_info                1458371         0
.debug_abbrev               105854         0
.debug_line                 402903         0
.debug_frame                 24828         0
.debug_str                  217386         0
.debug_line_str              19959         0
.debug_loclists             180953         0
.debug_rnglists              13116         0
Total                      2629110
```
