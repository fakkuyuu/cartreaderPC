# GBA direct-word HW3 analysis

- Firmware source: `d6d58654d1446ed9e76cebd9b309a5cc933e25fe`, branch `experiment/speed-r128-gba-inline-crc32-512-direct-word`.
- Baseline: [eeb36468 HW3](../eeb36468-hw3/README.md). Same Portable V15.5 HW3 configuration and compiler/linker settings.
- Toolchain: avr-gcc.exe (GCC) 15.2.0; GNU objdump (GNU Binutils) 2.45.
- Flash: **200,012 / 253,952 B** (`.text` 199,074 B + `.data` 938 B). Baseline delta **+920 B**.
- Static RAM: **5,018 / 8,192 B** (`.data` 938 B + `.bss` 4,072 B + `.noinit` 8 B). Baseline delta **0 B**.
- ELF SHA-256: `a4934c219b3a51089d3fe58db100c14173747a8ab3c999ed350b181c456b95bd`
- HEX SHA-256: `25508570b291137eee3ebfc20ff0bb7a0e9c59c8ffe8d5c6e287d72df7095dcd`

`avr-objdump-d-S.txt` is the complete output of `avr-objdump -d -S` on this build's ELF. All 79,450 instruction lines match `avr-objdump -d`. The tool reported 5 DWARF diagnostics, so source annotations can be incomplete.

```text
Cart_Reader.ino.elf  :
section                       size      addr
.data                          938   8389120
.text                       199074         0
.bss                          4072   8390058
.noinit                          8   8394130
.comment                        18         0
.note.gnu.avr.deviceinfo        64         0
.debug_aranges                1080         0
.debug_info                1457318         0
.debug_abbrev               105854         0
.debug_line                 403585         0
.debug_frame                 24804         0
.debug_str                  217293         0
.debug_line_str              19955         0
.debug_loclists             180098         0
.debug_rnglists              13116         0
Total                      2627277
```
