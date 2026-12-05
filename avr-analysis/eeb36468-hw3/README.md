# GBA mode 38 AVR analysis

Source commit: `eeb36468e4e838c9538cb332fcb99da6945a3e66`. The ELF comes from the HW3 build uploaded to COM5. Verbose reproduction used the same HW3 configuration and yielded the identical Intel HEX (SHA-256 `d663b8929b1692968a0ea197b0c45b152328a91cf578b6719fe0f10899e6585b`).

- Portable V15.5, Arduino Mega 2560 (ATmega2560 / 16 MHz), FQBN `arduino:avr:mega:cpu=atmega2560`.
- C compiler: avr-gcc.exe (GCC) 15.2.0
- C++ compiler: avr-g++.exe (GCC) 15.2.0
- Disassembler: GNU objdump (GNU Binutils) 2.45
- Symbols: GNU nm (GNU Binutils) 2.45
- Actual compiler and linker arguments are in `compile-link-commands.txt`. The Arduino builder added `-Wl,--relax -flto-partition=none` through `compiler.c.elf.extra_flags`.
- Flash: **199,092 / 253,952 B** (`.text` 198,154 B + `.data` 938 B).
- Static RAM: **5,018 / 8,192 B** (`.data` 938 B + `.bss` 4,072 B + `.noinit` 8 B). Remaining before stack/heap: 3,174 B.

`avr-objdump-d-S.txt` is the complete output of `avr-objdump -d -S`. The installed objdump reported 5 DWARF diagnostics, so source annotations can be incomplete. All 79,071 disassembled instruction lines were checked for equality against `avr-objdump -d` from the same ELF. `avr-nm-size-sort.txt` is the complete output of `avr-nm -S --size-sort`.

ELF SHA-256: `5643cc8c145a299b8a7f0c49a620813c6d3cb1a771c9073c04a9bbaaa71aba68`.

```text
Cart_Reader.ino.elf  :
section                       size      addr
.data                          938   8389120
.text                       198154         0
.bss                          4072   8390058
.noinit                          8   8394130
.comment                        18         0
.note.gnu.avr.deviceinfo        64         0
.debug_aranges                1080         0
.debug_info                1455022         0
.debug_abbrev               105854         0
.debug_line                 401904         0
.debug_frame                 24744         0
.debug_str                  217136         0
.debug_line_str              19959         0
.debug_loclists             178476         0
.debug_rnglists              13116         0
Total                      2620545
```
