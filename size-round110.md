# Size round 110

Base 67ffea291bec8c0eae3ba027d1322feb882296a3; HW3 FLASH OFF: 197652 B flash, 6021 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round110).

| Candidate | Independent commit | Change |
|---|---|---|
| r110-sd-browser-failure-prefix | e65a5abbcf4ffb7dd89b52b672a2972c5f180a25 | Share the failure message prefix and false return, keeping all failure branches and exact serial bytes. |
| r110-profile-payload-caption | 86a38e94a0424680b96ac323249d3d22111f4e59 | Factor the common suffix of five post-transfer profiling lines after the timed region. |
| r110-benchmark-baud-flash-table | ddd745e8b562c2cdabbafbdb00ffcbd3ebba004a | Use one seven-element flash baud table for the sweep and indexed test. |
| r110-physical-sd-rooted-path | fccf139669d1393dab9e3973ab3594f864ab418b | Share the same length check and slash-prefixed copy. Preserve chdir root handling and remote dispatch. |
| r110-tx-test-file-path | 85164cd00ece72fda1df3263401d899f47bf0f89 | Share the flash path used to create and reopen the diagnostic file. |
| r110-tx-test-line-prefix | ea34ae9b75f0e9e1962629301f58f3b383d97f79 | Emit the shared prefix once in code for five diagnostic lines. Keep measured transfer interval unchanged. |
| r110-md-eeprom-setting-runs | f4779839fb7ebcd7c59f589578d073568d8a7525 | Keep all 38 checksum keys in order and store EEPROM settings at run boundaries; all mappings verified. |
| r110-md-sonic-two-revisions | a5693c116378476f676ea717c74c7a939f478751 | Match one 13-byte ROM header prefix and its three revision characters. The 14-byte lock-on ID is explicitly terminated. |
| r110-menu-label-suffixes | 739a3120de5cb16ec2d43ee44d16ed435028d166 | Address existing null-terminated flash string suffixes: 'RAM Size: ', 'Type: '. |
| r110-status-label-suffixes | f9091631e1d49ddda1d8641a89863802292e5faf | Address existing null-terminated flash string suffixes: 'ERROR', 'Error', 'Unknown', 'failed'. |
| r110-capacity-label-suffixes | 3185a0d061e52c7fc01d2370dac5024ddce2ad29 | Address existing null-terminated flash string suffixes: '4K EEPROM', 'FLASH', '2 MB'. |
| r110-unit-label-suffixes | b84e92f620522b783961e813e00e298b5cd1d6f2 | Address existing null-terminated flash string suffixes: ' bytes', ' KB', ' MB', '...'. |
| r110-gb-mbc-write-mode-captions | b533201f7cd7d778f2bd767375504f5ed61ab6c5 | Compose the six MBC1/3/5 audio and WR banners before flash writes; keep exact text and a single newline. |
| r110-gba-ereader-region-id | d4c3a4341cf081caf3904b8644f6cfab5ae9856f | Match the common PSA prefix, valid region and terminator for the two e-Reader flash bank exceptions. |
| r110-baud-probe-round-loop | 54b47c1b0b1a742950f02d480a3f8058dd85c67f | Share the 16/128 probe rounds, retaining early exit, restore order, wait times and callers distinct fallback handling. |
| r110-n64-fram-type-captions | cf2ee7969796bc88899bfacc4070fae99e130467 | Share the Type prefix across four FlashRAM type messages; preserve all identification logic. |
