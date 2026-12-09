# Protected FAST integration

Request: phase53-elf-recheck
Profile: fast15-v1-gba1-none

Firmware commit: 87397811d24c94e6af8813916482a6b501a47a5c
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48234076951

HW3 baseline: 233662 B Flash / 5144 B static RAM.
HW3 final: 233662 / 5144 B; delta 0 / 0 B.
HW5 baseline: 219308 / 5156 B.
HW5 final: 219308 / 5156 B; delta 0 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal HW3/HW5 or RAM profile may increase; optional Flash growth is prohibited except the explicitly authorized, run-scoped Phase 52 allowance (up to 4 B for the three named menu candidates in extra-FLASH8-GBX). If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p53-bounded-hex-recheck | -522 | -2 | -522 | -2 | -522 | -2 | rejected | extra-FLASH-FLASH8-GBX-SNES-HW3: Flash/RAM policy rejected (104 / 0 B relative to current) |
| p53-snes-checksum-gate-recheck | 14 | 0 | 10 | 0 |  |  | rejected | Independent normal Flash/RAM increase |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
| --- | --- | --- | ---: | ---: | --- |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p53-bounded-hex-recheck | HW3 | 233662/5144 (current) | 233140/5142 | -522/-2 | ok | ok |  |
| p53-bounded-hex-recheck | HW5 | 219308/5156 (current) | 218786/5154 | -522/-2 | ok | ok |  |
| p53-bounded-hex-recheck | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172068/4791 (current) | 172172/4791 | 104/0 | ok | rejected | Flash/RAM policy rejected (104 / 0 B relative to current) |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 233662 | 5144 | 0 | 0 | ok |
| HW5 | 219308 | 5156 | 0 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW3 | 172068 | 4791 | 0 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW5 | 163996 | 4801 | 0 | 0 | ok |
| extra-FLASH-GBX-HW3 | 147206 | 4715 | 0 | 0 | ok |
| extra-FLASH-GBX-HW5 | 140054 | 4727 | 0 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW3 | 167068 | 4772 | 0 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW5 | 158912 | 4782 | 0 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW3 | 144066 | 4605 | 0 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW5 | 137006 | 4617 | 0 | 0 | ok |
| extra-FLASH8-GBX-HW3 | 139312 | 4601 | 0 | 0 | ok |
| extra-FLASH8-GBX-HW5 | 132358 | 4613 | 0 | 0 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
