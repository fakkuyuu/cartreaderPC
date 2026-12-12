# Round 85

Baseline 200456 B / RAM 6059 B; standard compiler flags. Candidate ledger reviewed (719 entries; one identity unavailable). Four larger extraction/consolidation candidates and four explicit noinline declarations with source signatures checked. MD helpers can conflict at insertion point; resolve semantically if deferred. No master or Config.h changes. Hardware and timing validation pending.

- r85-snes-checksum-ranges: `00da844e8058ad80559dbbd6d79a8f372ac1ce70` — Share four checksum block accumulation loops with fixed or local bounds; preserve 16-bit sum and dynamic file-size loops.
- r85-md-lockon-outline: `a0d2e8312525bcb5a5574facc57a0ef45be7d93c` — Outline Sonic and Knuckles lock-on detection without changing reads, comparisons or bank writes.
- r85-md-save-detection-outline: `1d1d8400cf8d4710321b4d5aacccaf5914482a1b` — Outline serial EEPROM detection and exceptions, preserving original order.
- r85-msx-size-selection-common: `518d481fc716e28bb9f1b5dbdf2725d86e9c65dc` — Share display-mode ROM/RAM selection loop, preserve endpoint validation, PC menu commands, button behavior and console-only branches.
- r85-snes-alt-db-noinline: `38763b12e7584a9fcf2a3c2dc3699fe232e9208a` — Explicit noinline declaration for alternative database config lookup.
- r85-snes-header-noinline: `97571ae789e34b9275ca0569dd44e3f70eb86e1d` — Explicit noinline declaration with boolean return for header check.
- r85-pce-size-detect-noinline: `83225b7e656bcd195f2fed2e882e021a8bdd2df6` — Add noinline to existing uint32_t declaration for ROM size detection.
- r85-n64-save-summary-noinline: `0cbcfa2bab255d5ecf00618a19d878e3139847e2` — Explicit noinline declaration matching save summary signature.
