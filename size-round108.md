# Size round 108

Base dfb89cf0277da78a11cb0f82490a1a33d0446a88; HW3 FLASH OFF: 198166 B flash, 6037 B static RAM. Sixteen independent candidates; eight concurrent builds. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round108).

| Candidate | Independent commit | Change |
|---|---|---|
| r108-vb-serial-capacities | 95f52027a40a3c578f238eea9eeb5c50b307e67d | Encode the 25 cartridge serials, ROM capacity and optional SRAM assignment in one flash table. |
| r108-ngp-manual-capacity | 2451681678a0a2cbdd728f40f68cbc4ba6f1b6ac | Derive the manual ROM capacity from the menu index, retaining the out-of-range behavior. |
| r108-vb-manual-capacity | a42a16f9f31a01ea8e406a317efcf4eed5cd5b4d | Derive the manual ROM capacity from the menu index, retaining the out-of-range behavior. |
| r108-n64-fram-status-template | 423b676ef47d737ebcfd3b7b5b99e0451aef4520 | Compare the same eight status bytes of each FlashRAM variant with one mutable expected pattern. |
| r108-n64-save-option-text | e928956ed56bc826f21c478b294484ffb0953a0f | Point the existing menu or status table at byte-identical shared PROGMEM strings. |
| r108-gb-system-picker-text | aedaea9f03003855db978a8b0e5e907b3a5b3ee0 | Point the existing menu or status table at byte-identical shared PROGMEM strings. |
| r108-sms-kib-size-options | 391655091596eaca2c57d7b33046ceb51d93df3c | Point the existing menu or status table at byte-identical shared PROGMEM strings. |
| r108-core-status-text-pointers | 87b79bbd67c579d1238b6419ea61e32d967380e3 | Point the existing menu or status table at byte-identical shared PROGMEM strings. |
| r108-n64-retry-close-text | 69277c0edabfe398a7d62f8179bb7b24d200faf7 | Share identical flash literals at their original call sites, with unchanged text and arguments. |
| r108-gba-output-path-format | 80a8c8dda400b0ebaf19c0ec0e2b2ee4e05053c0 | Share identical flash literals at their original call sites, with unchanged text and arguments. |
| r108-gb-accessory-save-name | 3d081fdd82c6927666fcc6c9dc6fe2c6688564d9 | Share identical flash literals at their original call sites, with unchanged text and arguments. |
| r108-pce-hucard-mode-text | 19ee21a624d235a48439c3ae1e38997afdee8a50 | Share identical menu labels between console menus and the corresponding standalone selections. |
| r108-snes-cartridge-title-text | f1e06e825f86ee05818e2301fff78c25dd40e9ae | Share identical menu labels between console menus and the corresponding standalone selections. |
| r108-nes-ines-option-text | 7f28e380b2342eca3e897b475d453fa11802fd90 | Share identical menu labels between console menus and the corresponding standalone selections. |
| r108-md-single-pass-id-prefix | fa1f5c40ed8220ea307650b71ac97c233b2c3747 | Compare each flash ID prefix in one pass, stopping at the first mismatch or the end of the prefix. |
| r108-gb-mapper-name-high-bit | e5a2af2519644be99a57aa8c5134f92b5aa33ec4 | Store mapper ID bit eight in the unused top bit of the name offset; preserve the separate range span. |
