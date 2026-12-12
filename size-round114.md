# Size round 114

Base 05a2726cfa06448af35289b98bf7afb37e70f97a; HW3 FLASH OFF: 196452 B flash, 5777 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. Round 113 retests both integrated. Selection used the round 113 ELF report and actual source guards; GB M161 title and checksum mapping, NGP signature single-byte mutations, and WS EEPROM command encoding were checked against the baseline logic. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round114).

| Candidate | Independent commit | Change |
|---|---|---|
| r114-ngp-report-text-fields | 2588d6fca7fcb7189feea30035ff3840e8071ec2 | Write the three report identity labels directly from flash and append the original text fields without temporary Strings. |
| r114-ngp-report-static-lines | 1fdb3d66634564f3d45ebf3aec8f7e6f783602d9 | Keep chip report captions and sector-status lines in flash, preserving all report bytes and line endings. |
| r114-ngp-license-signature | 6bffcfa8decd17af6e0a1dc03c41d6ca20f278d5 | Compare the identical 19-byte suffix once, retaining both complete 28-byte cartridge signatures. |
| r114-nes-save-fallback-formats | d26e570c5b1c6a9bd1589dd0565efc6d00085ae0 | Move both fallback title formats to program memory with unchanged width, flags and truncation. |
| r114-nes-save-file-formats | 8577a0d2601b7593dc39b54cae7593f003234218 | Build the save file and numbered directory using flash format strings, keeping limits and retries. |
| r114-sms-header-signatures | f749c33cb7c529570d0961e00ecbdd0bc86117fe | Move three header signatures to flash; use the same Sega signature to compare and to restore the name. |
| r114-ws-eeprom-opcode-width | dbbd4b3dcd62b6b1aeac63b59259e1cb82eb2639 | Encode the same little-endian EEPROM command using the two fixed address widths; leave clock and GPIO routines intact. |
| r114-auto-title-predicate | 33a8ce59a65f03e5ef1d9a9caa85160bf22913b0 | Use the existing preset-and-title eligibility predicate for the standalone title overlay. |
| r114-pce-bankram-path-formats | 7c79c55312d18971aa9632d38f0125bb38caf725 | Keep the numbered Tennokoe save name and RAM directory format strings in program memory. |
| r114-gb-m161-title-entry | edcd786f53a88334a8a37f588f59ced2712d82e1 | Match the M161 title and its unique checksum in the existing exception table, preserving its special mapper assignment. |
| r114-snes-fallback-code-cursor | 7d465a227f0efd75190af9aab7c25b5d21785f94 | Build fallback SHVC names with one output cursor and the original ASCII ranges, keeping the UNKNOWN fallback. |
| r114-n64-multicart-title | f4ae0fc0c2ec503854e10ec21d15816ea6582813 | Match the 18-in-1 identification string directly from program memory, preserving exact termination. |
| r114-browser-discard-partial | 55a0402808781ce7412a9b36790c2c31d5632fac | Share cancellation and write-error cleanup while retaining the close order, removal and diagnostics. |
| r114-browser-dot-components | 3c69a50dc7b048049ab6acebe11af56d786c8958 | Recognize the two rejected dot components with bounded short-circuit byte tests; retain slash and empty-name rejection. |
| r114-title-invalid-char-set | 168e3f0a32b18f7f6a09be49dc918b3fb8383f60 | Use one flash string for the nine forbidden printable filename characters, retaining the original isprint and underscore behavior. |
| r114-log-prompt-prefix-strings | 21d20a9d05b6d4e8e9e182b36fefdffd77234b01 | Compare the original 14- and 10-byte log suppression prefixes against the existing flash prompt constants. |
