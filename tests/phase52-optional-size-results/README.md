# Protected FAST integration

Request: phase52-optional-size
Profile: fast15-v1-gba1-none

Firmware commit: 8a4468c2fe89ac1f9001e716f97dc74de12ee8c2
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48215744349

HW3 baseline: 234290 B Flash / 5144 B static RAM.
HW3 final: 234290 / 5144 B; delta 0 / 0 B.
HW5 baseline: 219920 / 5156 B.
HW5 final: 219920 / 5156 B; delta 0 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal HW3/HW5 or RAM profile may increase; optional Flash growth is prohibited except the explicitly authorized, run-scoped Phase 52 allowance (up to 4 B for the three named menu candidates in extra-FLASH8-GBX). If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p52-flash-id-common | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH8-GBX-HW3 |
| p52-flash-menu-file | 0 | 0 | 0 | 0 | 0 | 0 | rejected | extra-FLASH-FLASH8-GBX-SNES-HW3: Flash/RAM policy rejected (6 / 0 B relative to current) |
| p52-flash-menu-blank | 0 | 0 | 0 | 0 | 0 | 0 | rejected | extra-FLASH-FLASH8-GBX-SNES-HW3: Flash/RAM policy rejected (4 / 0 B relative to current) |
| p52-flash-menu-elapsed | 0 | 0 | 0 | 0 | 0 | 0 | rejected | extra-FLASH-FLASH8-GBX-SNES-HW3: Flash/RAM policy rejected (4 / 0 B relative to current) |
| p52-flash-id-read8 | 0 | 0 | 0 | 0 |  |  | pending_conflict | Semantic merge and remeasurement required |
| p52-flash-erase-poll | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p52-flash-word-blank | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p52-flash-word-verify | 0 | 0 | 0 | 0 |  |  | pending_conflict | Semantic merge and remeasurement required |
| p52-flash-word-read | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH16-FLASH8-GBX-HW3 |
| p52-gbs-read-bank | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p52-gbs-verify-bank | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH-GBX-HW3 |
| p52-gbs-blank-bank | 0 | 0 | 0 | 0 |  |  | rejected | Feature policy rejected: extra-FLASH-GBX-HW3 |
| p52-sfm-map-program | 0 | 0 | 0 | 0 | 0 | 0 | adopted | All required profile size and protected instruction guards passed |
| p52-nesmaker-unlock | 0 | 0 | 0 | 0 |  |  | rejected | Program "python.exe" ended with non-zero exit code: 1 (0x00000001). |
| p52-n64-accessory-verify-file | 2 | 0 | 4 | 0 |  |  | rejected | Independent normal Flash/RAM increase |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
| --- | --- | --- | ---: | ---: | --- |
| p52-flash-id-common | extra-FLASH16-FLASH8-GBX | HW3 | -116 | 0 | ok |
| p52-flash-id-common | extra-FLASH16-FLASH8-GBX | HW5 | -110 | 0 | ok |
| p52-flash-id-common | extra-FLASH8-GBX | HW3 | 30 | 0 | ok |
| p52-flash-id-common | extra-FLASH8-GBX | HW5 | 40 | 0 | ok |
| p52-flash-menu-file | extra-FLASH16-FLASH8-GBX | HW3 | -70 | 0 | ok |
| p52-flash-menu-file | extra-FLASH16-FLASH8-GBX | HW5 | -70 | 0 | ok |
| p52-flash-menu-file | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-file | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH16-FLASH8-GBX | HW3 | -62 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH16-FLASH8-GBX | HW5 | -62 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-blank | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH16-FLASH8-GBX | HW3 | -182 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH16-FLASH8-GBX | HW5 | -222 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-menu-elapsed | extra-FLASH8-GBX | HW5 | 4 | 0 | ok |
| p52-flash-id-read8 | extra-FLASH8-GBX | HW3 | -56 | 0 | ok |
| p52-flash-id-read8 | extra-FLASH8-GBX | HW5 | -54 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES | HW3 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES | HW5 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH8-GBX | HW3 | -26 | 0 | ok |
| p52-flash-erase-poll | extra-FLASH8-GBX | HW5 | -26 | 0 | ok |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX | HW3 | -24 | 0 | ok |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX | HW5 | -24 | 0 | ok |
| p52-flash-word-verify | extra-FLASH16-FLASH8-GBX | HW3 | -130 | 0 | ok |
| p52-flash-word-verify | extra-FLASH16-FLASH8-GBX | HW5 | -132 | 0 | ok |
| p52-flash-word-read | extra-FLASH16-FLASH8-GBX | HW3 | 4 | 0 | ok |
| p52-flash-word-read | extra-FLASH16-FLASH8-GBX | HW5 | -14 | 0 | ok |
| p52-gbs-read-bank | extra-FLASH-GBX | HW3 | -18 | 0 | ok |
| p52-gbs-read-bank | extra-FLASH-GBX | HW5 | -18 | 0 | ok |
| p52-gbs-verify-bank | extra-FLASH-GBX | HW3 | 68 | 0 | ok |
| p52-gbs-verify-bank | extra-FLASH-GBX | HW5 | 68 | 0 | ok |
| p52-gbs-blank-bank | extra-FLASH-GBX | HW3 | 60 | 0 | ok |
| p52-gbs-blank-bank | extra-FLASH-GBX | HW5 | 60 | 0 | ok |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES | HW3 | -52 | 0 | ok |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES | HW5 | -48 | 0 | ok |
| p52-nesmaker-unlock | extra-FLASH-GBX-NES | HW3 | -24 | 0 | ok |
| p52-nesmaker-unlock | extra-FLASH-GBX-NES | HW5 | -24 | 0 | ok |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p52-flash-menu-file | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-flash-menu-file | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-flash-menu-file | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172304/4791 (current) | 172310/4791 | 6/0 | ok | rejected | Flash/RAM policy rejected (6 / 0 B relative to current) |
| p52-flash-menu-blank | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-flash-menu-blank | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-flash-menu-blank | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172304/4791 (current) | 172308/4791 | 4/0 | ok | rejected | Flash/RAM policy rejected (4 / 0 B relative to current) |
| p52-flash-menu-elapsed | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-flash-menu-elapsed | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-flash-menu-elapsed | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172304/4791 (current) | 172308/4791 | 4/0 | ok | rejected | Flash/RAM policy rejected (4 / 0 B relative to current) |
| p52-flash-erase-poll | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172330/4791 (current) | 172304/4791 | -26/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164254/4801 (current) | 164228/4801 | -26/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-GBX-HW3 | 147424/4715 (current) | 147424/4715 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-GBX-HW5 | 140264/4727 (current) | 140264/4727 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-GBX-SFM-SNES-HW3 | 167356/4772 (current) | 167356/4772 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH-GBX-SFM-SNES-HW5 | 159186/4782 (current) | 159186/4782 | 0/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH16-FLASH8-GBX-HW3 | 144318/4605 (current) | 144292/4605 | -26/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH16-FLASH8-GBX-HW5 | 137244/4617 (current) | 137218/4617 | -26/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH8-GBX-HW3 | 139540/4601 (current) | 139514/4601 | -26/0 | ok | ok |  |
| p52-flash-erase-poll | extra-FLASH8-GBX-HW5 | 132572/4613 (current) | 132546/4613 | -26/0 | ok | ok |  |
| p52-flash-word-blank | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-flash-word-blank | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172304/4791 (current) | 172304/4791 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164228/4801 (current) | 164228/4801 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-GBX-HW3 | 147424/4715 (current) | 147424/4715 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-GBX-HW5 | 140264/4727 (current) | 140264/4727 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-GBX-SFM-SNES-HW3 | 167356/4772 (current) | 167356/4772 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH-GBX-SFM-SNES-HW5 | 159186/4782 (current) | 159186/4782 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX-HW3 | 144292/4605 (current) | 144268/4605 | -24/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH16-FLASH8-GBX-HW5 | 137218/4617 (current) | 137194/4617 | -24/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH8-GBX-HW3 | 139514/4601 (current) | 139514/4601 | 0/0 | ok | ok |  |
| p52-flash-word-blank | extra-FLASH8-GBX-HW5 | 132546/4613 (current) | 132546/4613 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172304/4791 (current) | 172286/4791 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164228/4801 (current) | 164210/4801 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-GBX-HW3 | 147424/4715 (current) | 147406/4715 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-GBX-HW5 | 140264/4727 (current) | 140246/4727 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-GBX-SFM-SNES-HW3 | 167356/4772 (current) | 167338/4772 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH-GBX-SFM-SNES-HW5 | 159186/4782 (current) | 159168/4782 | -18/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH16-FLASH8-GBX-HW3 | 144268/4605 (current) | 144268/4605 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH16-FLASH8-GBX-HW5 | 137194/4617 (current) | 137194/4617 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH8-GBX-HW3 | 139514/4601 (current) | 139514/4601 | 0/0 | ok | ok |  |
| p52-gbs-read-bank | extra-FLASH8-GBX-HW5 | 132546/4613 (current) | 132546/4613 | 0/0 | ok | ok |  |
| p52-sfm-map-program | HW3 | 234290/5144 (current) | 234290/5144 | 0/0 | ok | ok |  |
| p52-sfm-map-program | HW5 | 219920/5156 (current) | 219920/5156 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172286/4791 (current) | 172286/4791 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164210/4801 (current) | 164210/4801 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-GBX-HW3 | 147406/4715 (current) | 147406/4715 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-GBX-HW5 | 140246/4727 (current) | 140246/4727 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES-HW3 | 167338/4772 (current) | 167286/4772 | -52/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH-GBX-SFM-SNES-HW5 | 159168/4782 (current) | 159120/4782 | -48/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH16-FLASH8-GBX-HW3 | 144268/4605 (current) | 144268/4605 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH16-FLASH8-GBX-HW5 | 137194/4617 (current) | 137194/4617 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH8-GBX-HW3 | 139514/4601 (current) | 139514/4601 | 0/0 | ok | ok |  |
| p52-sfm-map-program | extra-FLASH8-GBX-HW5 | 132546/4613 (current) | 132546/4613 | 0/0 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 234290 | 5144 | 0 | 0 | ok |
| HW5 | 219920 | 5156 | 0 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW3 | 172286 | 4791 | -44 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW5 | 164210 | 4801 | -44 | 0 | ok |
| extra-FLASH-GBX-HW3 | 147406 | 4715 | -18 | 0 | ok |
| extra-FLASH-GBX-HW5 | 140246 | 4727 | -18 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW3 | 167286 | 4772 | -70 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW5 | 159120 | 4782 | -66 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW3 | 144268 | 4605 | -50 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW5 | 137194 | 4617 | -50 | 0 | ok |
| extra-FLASH8-GBX-HW3 | 139514 | 4601 | -26 | 0 | ok |
| extra-FLASH8-GBX-HW5 | 132546 | 4613 | -26 | 0 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
