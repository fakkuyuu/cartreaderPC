# Size round 116

Base 057a389a551bbb35b9aadee474c9a21e57741e26. HW3 FLASH OFF: 194900 B flash and 5509 B static RAM. Each of the 16 firmware candidates has this commit as its sole parent. Build options match round 115.

Round 115 final ELF: setDbSaveTitle 246 B, physicalCwd 64 B of initialized storage, strcasecmp 38 B. These are investigation targets, not estimated savings. The two remaining kinds of strcasecmp calls are measured separately. The NGP display and report still use separate flash instances for identical labels.

Host equivalence checks exercised ASCII extension case variants and single-byte substitutions, NGP sector boundaries, and all 256 WonderSwan developer IDs. Hardware is untested. Measured deltas, cumulative decisions and final size will be recorded by Actions under round116 on the results branch.

| Candidate | Independent commit | Change |
|---|---|---|
| r116-db-title-extension-bytes | 70fad275ea23bb00902952630d690f7eb852c37e | Recognize the same four ASCII case-insensitive extensions with one shared suffix pointer and no extension strings. |
| r116-pc-root-db-extension | 4fc85b7685bcaba876e179391d6bb80dd2f5d8cd | Check the four ASCII extension bytes directly for root database routing. Keep read flags, slash filtering and remote routing unchanged. |
| r116-sd-cwd-zero-initializer | 784a33690a1b9fd02b227aa539d0c5b58f920704 | Represent the initial physical working directory with zero-initialized storage; resolve it to the same root before composing a relative path. |
| r116-md-lockon-sonic-digit | 01d922783868215dbefa4e9644b7aaaf132cbf78 | Use the known end of the SnK_ prefix and one Sonic suffix for mode 2 through 4; retain the lock-on header read and the mode 5 name. |
| r116-mpk-report-number-suffix | 4c7398d5464933d82d0a7a7ba3d3e869b297b9b0 | Format each existing signed folder number and suffix together, keeping the EEPROM update between the two name operations. |
| r116-title-forbidden-character-set | 49b6c1d29bdc177d6fe6016699c83bc73b68e532 | Share one flash-resident character set across database save names and ROM header sanitization; retain distinct control-byte and underscore rules. |
| r116-ws-ngp-output-path | c21f82c43ba0818df9f76be9a41741de0de75f5b | Share the optional bounded dump path formatter across WS and NGP. The actual names, truncation, and directory operations stay identical. |
| r116-checksum-log-name-formatter | 1833863eaf7bd89a8b483d6d7d0fca7f6c535a87 | Reuse the existing title.extension formatter for GB/GBA checksum file names and the global log copy. All ROM names fit in the destination. |
| r116-ngp-sector-distance | ae70a2b59bb5e748ba097388a2a8655bbed62c23 | Recognize the three boot-sector offsets through one unsigned distance and a shared bit test. Sector visits, status reads and order are unchanged. |
| r116-ngp-status-suffix | c3a066fb55f88a75d1c2ed6e9603aa718bda38c2 | Use one flash word for both protection statuses and select its suffix after exactly one existing status read. |
| r116-ngp-scan-warning-newlines | cbbb7b7e5a331e1474f9cda0a6d8bdc1b64fb08b | Keep only the long 32-Mbit warning in flash and emit the three existing empty lines directly; retain the report text and line endings. |
| r116-pc-finish-checkpoint | 60faee150399d7de6d0a419cc1acac14012ef937 | Share completion of the periodic and final stream checkpoint; preserve expected end offsets, error/cancel handling, flush and baud order. |
| r116-standalone-header-menu-kind | 96cad8b9868c54332546202c82b7bedb4ee34053 | Classify the three distinct entry-menu titles once with the existing PROGMEM equality routine, shared by preset display and target selection. |
| r116-ws-fixed-vendor-destination | 1add142315d564125e83cfe6b40b7669398afbc0 | Specialize the private developer decoder for its sole five-byte destination. Preserve all packed names, special codes and uppercase numeric fallback. |
| r116-ngp-app-report-labels | e06889e8262b51b4abf873f7048dcfba3745c0e7 | Use identical flash objects for the on-screen and report copies of App ID and App version; preserve output channel, punctuation and spacing. |
| r116-gb-checksum-directory | 443d6bb3a6dc65861bcf18357aada16dc0f1bf51 | Enter the just-formatted GB/ROM directory directly. Its fixed leading GB/ROM/ prefix precludes the generic root sentinel. |
