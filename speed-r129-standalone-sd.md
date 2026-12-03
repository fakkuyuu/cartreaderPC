# Standalone SD speed experiment (separate from round 129 size candidates)

Base: a41957d5faa38f97363dea6d0c1e51fc7777aa7c (round 128: 188522 B Flash / 5008 B static RAM; these are baseline, not measurements of this branch).
Scope: MD ordinary standalone ROM, aligned GBA normal 512-byte ROM reader (also legacy PC fallback), N64 standalone/physical-SD fast read CRC32. Raw 2M transport and Config.h unchanged.

- MD: use an 8-bit wrap counter and invariant middle/high address bytes; read data into local bytes and preserve the checksum/header exclusion. GPIO writes, order, 7 NOPs, buffer sizes and special-cart fallback stay unchanged.
- GBA: 8-bit wrap counter; AD16..23 remain driven across each aligned block; remove repeated high-port DDR and data writes, retaining one explicit address-setup NOP and all four RD wait NOPs. CS/RD transactions and byte order unchanged. The last 256-byte EEPROM-ROM padding correction is untouched.
- N64: split full reflected CRC32 byte contribution into two independent nibble tables, reusing the existing 64-byte table for the upper nibble; add 64 bytes of PROGMEM for the lower nibble. Inline just the on-reader fast-dump update. No GPIO changes; the original five RD wait NOPs remain. The upstream V15.5 already has a full 256-entry CRC32 table; the compact split variant is a separate speed/size tradeoff, not an assumed upstream speed gain.

Review: all 16,777,216 GBA word addresses in aligned blocks (also covers ordinary MD geometry) checked for exact equivalence; all 256 CRC32 table indices and 8704 CRC state/byte basis cases checked against bitwise and current implementation. No AVR build or hardware run yet. Additional Flash and cycle counts are unmeasured; no extra static RAM or heap allocation introduced by these changes. Ordinary CI intentionally skipped on this experimental push.

## A/B hardware check (HW3, same SD card, same ROM and settings)
1. Build the exact base and this branch with identical Config.h, toolchain, and enabled modules; record Flash/static RAM, no changes to master.
2. Test ordinary MD ROM (header excluded from checksum), GBA ordinary ROM and 32 MiB EEPROM cartridge (padding), and a known N64 ROM (Z64 byte order).
3. Measure full dump + checksum time, and if possible separate read/verification times; repeat three times per version. Compare byte lengths and independent SHA-256/CRC32 against the baseline and a known good dump. Check MD special cartridges and GBA fallback if relevant.
4. Reject a candidate if any CRC/byte mismatch, mapper/timing regression, or no repeatable speed gain; isolate changes before porting to upstream. Do not claim speed improvement or publish upstream until measured.
