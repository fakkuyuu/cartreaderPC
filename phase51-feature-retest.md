# Optional-feature FAST measurements

The default FAST15 profile is unchanged. The normal build must not grow, and at least one normal or feature HW3 profile must shrink; every measured HW3/HW5 profile must pass its linked instruction guards and must not grow. Extra profiles use only the listed ENABLE_* core/features plus GBX, so enabling an optional module does not force every console into one oversized firmware. The actual published Config.h is unchanged. Conditional ENABLE guards on changed old/new source lines automatically select optional profiles, and candidate feature_profiles can explicitly supplement ambiguous conditions. Feature configurations are measurement-only. Future rounds inherit the optional profile set by accepted firmware SHA from the ledger. Real build failures remain visible; no guard is waived.

Retest phase 51's twelve previously unmeasured patches on the phase 51 firmware, keeping its accepted -24 B common display change.

| Candidate | Extra profile | Commit |
|---|---|---|
| p51x-gbm-erase-preflight | extra-FLASH-GBX | `1439c52159f6947da219d861a3b86721672d0206` |
| p51x-gbm-hidden-mapping-entry | extra-FLASH-GBX | `34a7d404f8c04a2b75cdd2aa2e47603a1ab8d3d2` |
| p51x-gbm-flash-id-prefix | extra-FLASH-GBX | `3f07141b01abf1fa353504f846706049015c4d7e` |
| p51x-pce-flash-command-entry | extra-FLASH-GBX-PCE | `d9fe94fab0f3acc5b5f73050d503b7c57b7a7601` |
| p51x-nes-flash-unsupported-prefix | extra-FLASH-GBX-NES | `fdb57b76af171f42c2909d57b7f3e56e12f996c2` |
| p51x-md-cfi-chip-record | extra-FLASH-GBX-MD | `475e719d5043cad614e0cdc1ae21702df78e2b90` |
| p51x-md-program-image-open | extra-FLASH-GBX-MD | `b54a405b006ea175138a9c2eca107eaf332a07c5` |
| p51x-sfm-hirom-switch-status | extra-FLASH-GBX-SFM-SNES | `d4cf4439ebdee83f961f9cfe169595938e47d56b` |
| p51x-gbm-direct-write-unlock | extra-FLASH-GBX | `075bb7ea69cd4e1bf652b31af882869ba36bf676` |
| p51x-np-erase-warning | extra-FLASH-GBX-SFM-SNES | `70f7fb84f9099b435aa21b785124583d2836ef2f` |
| p51x-repro-id-size-report | extra-FLASH-GBX-N64 | `e2103ac932cefd1aa347380208e467759f76ef9d` |
| p51x-cfi-reset-prompt | extra-FLASH-FLASH8-GBX-MD-SNES | `811830d316e2399ecb4390ed54c8735ff67c4c93` |
