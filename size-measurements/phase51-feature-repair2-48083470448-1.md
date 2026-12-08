# phase51-feature-repair2 independent FAST measurements

Base: `4e5772c363b665a9c4088ff5d4412feb44464094`.

| Candidate | HW3 Flash B | HW3 RAM B | HW5 Flash B | HW5 RAM B | HW3 guard | HW5 guard | Status |
| --- | ---: | ---: | ---: | ---: | --- | --- | --- |
| p51fix2-gbm-erase-preflight | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-gbm-hidden-mapping-entry | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-gbm-flash-id-prefix | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-pce-flash-command-entry | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-nes-flash-unsupported-prefix | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-md-cfi-chip-record | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-md-program-image-open | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-sfm-hirom-switch-status | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-gbm-direct-write-unlock | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-np-erase-warning | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-repro-id-size-report | 0 | 0 | 0 | 0 | ok | ok | ok |
| p51fix2-cfi-reset-prompt | 0 | 0 | 0 | 0 | ok | ok | ok |

## Independent optional-feature measurements

| Candidate | Profile | Board | Flash B | RAM B | Guard |
| --- | --- | --- | ---: | ---: | --- |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX | HW3 | -86 | 0 | ok |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX | HW5 | -86 | 0 | ok |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX | HW3 | -72 | 0 | ok |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX | HW5 | -72 | 0 | ok |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX | HW3 | -16 | 0 | ok |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX | HW5 | -16 | 0 | ok |
| p51fix2-pce-flash-command-entry | extra-FLASH-GBX-PCE | HW3 | -48 | 0 | ok |
| p51fix2-pce-flash-command-entry | extra-FLASH-GBX-PCE | HW5 | -48 | 0 | ok |
| p51fix2-nes-flash-unsupported-prefix | extra-FLASH-GBX-NES | HW3 | -16 | 0 | ok |
| p51fix2-nes-flash-unsupported-prefix | extra-FLASH-GBX-NES | HW5 | -16 | 0 | ok |
| p51fix2-md-cfi-chip-record | extra-FLASH-GBX-MD | HW3 | 60 | 0 | ok |
| p51fix2-md-cfi-chip-record | extra-FLASH-GBX-MD | HW5 | 60 | 0 | ok |
| p51fix2-md-program-image-open | extra-FLASH-GBX-MD | HW3 | 26 | 0 | ok |
| p51fix2-md-program-image-open | extra-FLASH-GBX-MD | HW5 | 28 | 0 | ok |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-SFM-SNES | HW3 | -48 | 0 | ok |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-SFM-SNES | HW5 | -52 | 0 | ok |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX | HW3 | -38 | 0 | ok |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX | HW5 | -38 | 0 | ok |
| p51fix2-np-erase-warning | extra-FLASH-GBX-SFM-SNES | HW3 | -58 | 0 | ok |
| p51fix2-np-erase-warning | extra-FLASH-GBX-SFM-SNES | HW5 | -58 | 0 | ok |
| p51fix2-repro-id-size-report | extra-FLASH-GBX-N64 | HW3 | 4 | 0 | ok |
| p51fix2-repro-id-size-report | extra-FLASH-GBX-N64 | HW5 | 2 | 0 | ok |
| p51fix2-cfi-reset-prompt | extra-FLASH-FLASH8-GBX-MD-SNES | HW3 | 0 | 0 | ok |
| p51fix2-cfi-reset-prompt | extra-FLASH-FLASH8-GBX-MD-SNES | HW5 | 0 | 0 | ok |
