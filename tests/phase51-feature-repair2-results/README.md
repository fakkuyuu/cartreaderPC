# Protected FAST integration

Request: phase51-feature-repair2
Profile: fast15-v1-gba1-none

Firmware commit: c4157bf0154dc5c7127f8c545b0ce560dc309e4f
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48083470448

HW3 baseline: 234290 B Flash / 5144 B static RAM.
HW3 final: 234290 / 5144 B; delta 0 / 0 B.
HW5 baseline: 219920 / 5156 B.
HW5 final: 219920 / 5156 B; delta 0 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal or optional HW3/HW5 profile may increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p51fix2-gbm-erase-preflight | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-gbm-hidden-mapping-entry | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-gbm-flash-id-prefix | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-pce-flash-command-entry | 0 | 0 | 0 | 0 |  |  | rejected | Independent speed guard requires review |
| p51fix2-nes-flash-unsupported-prefix | 0 | 0 | 0 | 0 |  |  | rejected | Independent speed guard requires review |
| p51fix2-md-cfi-chip-record | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH-GBX-MD-HW3 |
| p51fix2-md-program-image-open | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH-GBX-MD-HW3 |
| p51fix2-sfm-hirom-switch-status | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-gbm-direct-write-unlock | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-np-erase-warning | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51fix2-repro-id-size-report | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH-GBX-N64-HW3 |
| p51fix2-cfi-reset-prompt | 0 | 0 | 0 | 0 |  |  | rejected | No independent Flash/RAM reduction in normal or feature HW3 |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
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

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p51fix2-gbm-erase-preflight | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-gbm-erase-preflight | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX-HW3 | 147600/4715 (current) | 147514/4715 | -86/0 | ok | ok |  |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX-HW5 | 140440/4727 (current) | 140354/4727 | -86/0 | ok | ok |  |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX-SFM-SNES-HW3 | 167634/4772 (current) | 167548/4772 | -86/0 | ok | ok |  |
| p51fix2-gbm-erase-preflight | extra-FLASH-GBX-SFM-SNES-HW5 | 159470/4782 (current) | 159384/4782 | -86/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX-HW3 | 147498/4715 (current) | 147426/4715 | -72/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX-HW5 | 140338/4727 (current) | 140266/4727 | -72/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX-SFM-SNES-HW3 | 167532/4772 (current) | 167462/4772 | -70/0 | ok | ok |  |
| p51fix2-gbm-hidden-mapping-entry | extra-FLASH-GBX-SFM-SNES-HW5 | 159368/4782 (current) | 159296/4782 | -72/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX-HW3 | 147514/4715 (current) | 147498/4715 | -16/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX-HW5 | 140354/4727 (current) | 140338/4727 | -16/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX-SFM-SNES-HW3 | 167548/4772 (current) | 167532/4772 | -16/0 | ok | ok |  |
| p51fix2-gbm-flash-id-prefix | extra-FLASH-GBX-SFM-SNES-HW5 | 159384/4782 (current) | 159368/4782 | -16/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-HW3 | 147424/4715 (current) | 147424/4715 | 0/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-HW5 | 140264/4727 (current) | 140264/4727 | 0/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-SFM-SNES-HW3 | 167404/4772 (current) | 167356/4772 | -48/0 | ok | ok |  |
| p51fix2-sfm-hirom-switch-status | extra-FLASH-GBX-SFM-SNES-HW5 | 159238/4782 (current) | 159186/4782 | -52/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX-HW3 | 147638/4715 (current) | 147600/4715 | -38/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX-HW5 | 140478/4727 (current) | 140440/4727 | -38/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX-SFM-SNES-HW3 | 167672/4772 (current) | 167634/4772 | -38/0 | ok | ok |  |
| p51fix2-gbm-direct-write-unlock | extra-FLASH-GBX-SFM-SNES-HW5 | 159508/4782 (current) | 159470/4782 | -38/0 | ok | ok |  |
| p51fix2-np-erase-warning | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p51fix2-np-erase-warning | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p51fix2-np-erase-warning | extra-FLASH-GBX-HW3 | 147426/4715 (current) | 147424/4715 | -2/0 | ok | ok |  |
| p51fix2-np-erase-warning | extra-FLASH-GBX-HW5 | 140266/4727 (current) | 140264/4727 | -2/0 | ok | ok |  |
| p51fix2-np-erase-warning | extra-FLASH-GBX-SFM-SNES-HW3 | 167462/4772 (current) | 167404/4772 | -58/0 | ok | ok |  |
| p51fix2-np-erase-warning | extra-FLASH-GBX-SFM-SNES-HW5 | 159296/4782 (current) | 159238/4782 | -58/0 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 234290 | 5144 | 0 | 0 | ok |
| HW5 | 219920 | 5156 | 0 | 0 | ok |
| extra-FLASH-GBX-HW3 | 147424 | 4715 | -214 | 0 | ok |
| extra-FLASH-GBX-HW5 | 140264 | 4727 | -214 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW3 | 167356 | 4772 | -316 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW5 | 159186 | 4782 | -322 | 0 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
