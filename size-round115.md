# Size round 115

Base aea04e1e6713236062c0d9a605b9317136be40c9; HW3 FLASH OFF: 196072 B flash, 5577 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. Round 114 final ELF: waitForFram 146 B, getCartInfo_GBA 588 B, finishDbSaveLog 474 B, PcFsFile::open 138 B. Source review excluded disabled controller-test and optional calibration paths. Host-side equivalence models covered single-byte FlashRAM response deviations and GBA EEPROM sample mismatches. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round115).

| Candidate | Independent commit | Change |
|---|---|---|
| r115-ngp-chip-id-fields | c912a5152e64d1e39acb402ea6d5b30673bb7bd1 | Emit chip IDs with the same base-16 unsigned conversion as Arduino String and flash labels; remove two temporary concatenations. |
| r115-ngp-sector-report-row | bb7653d5623d1ab7f7a8e5f1f93f22d6442c0bbb | Stream the sector number, base-16 address and separators without String concatenation; preserve the existing report spelling and newline. |
| r115-gba-eeprom-sample-period | 10f461d2109a360dcb02e8d335083dbf36a2cdac | Compare the same 504 pairs in the already captured SRAM sample with memcmp, preserving the EEPROM type and all bus transactions. |
| r115-n64-fram-response-fields | 2a44b87ca600907cfd95a87183453ebe212fd102 | Compare the constant status prefix in flash and the three remaining bytes in place, preserving every variant and the eight-byte read. |
| r115-core-rom-log-start | a94274e5ba3e88b644a25a05116b7ea040ce7acd | Share the existing physical ROM-start log checks and timestamp write between the common directory code and GBA. |
| r115-save-summary-crc-render | 3340329238e5c393df51bf1c7a98ccbf70700656 | Use the existing uppercase eight-digit converter for the save CRC; all reads, CRC calculations and log output stay identical. |
| r115-msx-sram-path-constants | 5e73410ff5c32c1b427bb27f162e8d4cd639121d | Move the RAM directory format and SRAM extension into program memory while preserving the original path construction. |
| r115-nes-save-crc-fallback-render | ace4a7174aadd0a3f0cbd396b30bd46891752411 | Build the CRC fallback title in its existing 40-byte buffer with a fixed four-byte prefix and eight hex digits. |
| r115-auto-device-answer | 4f13dd19d0412abd6fe27dddcbc18691b05b7303 | Choose the optional MD, N64 or SNES device answer once per menu, preserving per-row selection priority and pagination. |
| r115-ws-paired-signature | 954afd2f4c512928f9374dc28979eecf8820b5e6 | Share the two-word signature checks at the BIOS and service-menu addresses. Keep short-circuit behavior and read order. |
| r115-pc-wire-path-length | 7c4f382adbe36f73819e225fae0c9e72f21d6701 | Share the 260-byte wire path length check across open, rename and path operations, leaving all error and send order intact. |
| r115-snes-split-lorom-flash-ids | 9f100ab9c9be980e2a651994343f5a3ba5400ca2 | Use a leading-character dispatch and flash suffix comparison for both exact 96-bank layout identifiers. |
| r115-core-log-open-mode | d4d0f57754cd10fdd287ef20babfb44791f3c7f8 | Use a single path with a suffix entry point and common flags for absolute and current-directory log opens. |
| r115-sv-write-pack-signature | 2a3e1dc56699c014db002d7bbeeb540aead270e0 | Keep the BS-X checksum format and expected ID in flash. Preserve the read expressions, uppercase checksum text and error handling. |
| r115-n64-header-crc-field | 7a041a903b3966135ec9c9c4980f094682b5d4bc | Format four bytes of the buffered big-endian CRC1 in order; the final eight hexadecimal characters and terminator match. |
| r115-tx-repeat-file-open | d53e895f1500dbb2e3b70d55e361efa91dc22c15 | Share the path copy and file open on the first and comparison runs, preserving each caller-specific failure action. |
