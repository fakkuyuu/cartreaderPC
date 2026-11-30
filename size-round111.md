# Size round 111

Base afa41960ea90244e144e40f619d6da5cfc85248d; HW3 FLASH OFF: 197280 B flash, 5937 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. Round 110 pending conflicts remain separately tracked. ELF selection reference: round110 auto-final analysis, handlePcMenuInputR82 3980 B and getCartInfo_MD 2848 B. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round111).

| Candidate | Independent commit | Change |
|---|---|---|
| r111-md-sonic-one-three-id-flash | 7b92c3a81014a5f675f118ceb22bce1c0b7de711 | Read both Sonic 1 prefixes and the exact Sonic 3 ID from program memory; preserve prefix lengths and the lock-on probe. |
| r111-md-exception-id-text | fd115c02d32e48b91a7ea8b549050e0071fd0810 | Keep four special-case product and title keys in flash, with original lengths and checksum guards. |
| r111-md-svp-region-prefixes | 9a5356bd54170539cad53e9aa4f152bd27c1784f | Move the exact two 11-byte SVP recognition keys to flash without changing cartridge reads. |
| r111-pc-led-status-frames | b6799656521e278ce443fb7f90f946c90b3eaafe | Use the two complete constant LED status messages in flash, retaining op 13, frame lengths and final newline. |
| r111-browser-error-message-pool | 1216585b1db056f2cac08c26d202c432b81b018f | Use one flash copy of each of the two repeated browser failure reasons; keep error reporting calls intact. |
| r111-pc-menu-storage-mode-prefix | 49c3bb9c711761b3a1e6da1e1867f1aa3f6105ee | Share the three storage-mode status prefixes. PcSerial still flushes on the same newline and 64-byte boundaries. |
| r111-cross-module-benchmark-verdict | d86af2d95489ba4888dda5030d1a467832a2d4b2 | Consolidate complete baud verdict messages across the menu and sweep, preserving the waits and reporting order. |
| r111-sd-fallback-rate-selection | 5c35ac40019413ce1dc71a41af26d75a9010a1d6 | Select the two fallback clock values from the attempt number; preserve default/4 MHz/1 MHz order and delays. |
| r111-ws-header-id-hex | bacdbf86757448130e99c19c5b8aa9ef8d090c8b | Use the existing uppercase fixed-width hex writer for cart ID and header checksum; retain terminators. |
| r111-ws-checksum-pair-hex | 7a4e9aa082368186154d89b5d513d43c034fa74c | Format the original two four-digit fields in the existing 11-byte report buffer. No change to checksum computation. |
| r111-snes-header-checksum-gates | 331f8541f4b43c3d2b245523a86d7a6958f4bb29 | Reuse the numeric checksum for the invalid-ROM-type override and pre-database filter; preserve the formatted global string. |
| r111-snes-db-query-formats | ec6e8d681621564970d53226016d5b11b022acc1 | Keep database query patterns in flash, keeping buffer sizes, IDs and separators unchanged. |
| r111-core-output-directory-patterns | 971d79dfb1e49372e1354ace03b486a9168e5210 | Move the three numbered output-directory formats to flash; preserve folder numbering and path length behavior. |
| r111-core-bounded-filename | 79249cd064bd60c98d18f5e1050aad69e06d4083 | Reuse the bounded title.extension formatter and one flash format in both file creation paths. |
| r111-core-numbered-log-pattern | 99d26819488f4f86d863dc93f35937669bb98e22 | Format the numbered log basename from one flash pattern instead of three separate strings. |
| r111-gba-padding-message-template | 120c434adb28578fc1a3f3491802300b54cdbd0f | Keep the padding status template in flash and copy to the same-sized writable display buffer; preserve RAM-text wrapping. |
