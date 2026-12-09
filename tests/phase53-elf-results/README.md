# Protected FAST integration

Request: phase53-elf
Profile: fast15-v1-gba1-none

Firmware commit: 87397811d24c94e6af8813916482a6b501a47a5c
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48222075989

HW3 baseline: 234290 B Flash / 5144 B static RAM.
HW3 final: 233662 / 5144 B; delta -628 / 0 B.
HW5 baseline: 219920 / 5156 B.
HW5 final: 219308 / 5156 B; delta -612 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal HW3/HW5 or RAM profile may increase; optional Flash growth is prohibited except the explicitly authorized, run-scoped Phase 52 allowance (up to 4 B for the three named menu candidates in extra-FLASH8-GBX). If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p53-bounded-hex | -522 | -2 | -522 | -2 |  |  | rejected | Independent speed guard requires review |
| p53-short-decimal | 0 | 0 | 0 | 0 |  |  | rejected | Phase 53: normal HW3 must actually shrink; optional-only reductions are not eligible |
| p53-msx-existing-digits | -130 | 0 | -130 | 0 | -130 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-nes-mapper-byte-digits | 0 | 0 | 0 | 0 |  |  | rejected | Phase 53: normal HW3 must actually shrink; optional-only reductions are not eligible |
| p53-n64-sram-span-shift | -24 | 0 | -24 | 0 | -24 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-snes-sa1-count-shift | -16 | 0 | -16 | 0 | -16 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-sd-bench-rate | 38 | 0 | 60 | 0 |  |  | rejected | Independent normal Flash/RAM increase |
| p53-browser-hash-outline | -120 | 0 | -120 | 0 | -120 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-snes-plan-power-two | 20 | 0 | 20 | 0 |  |  | rejected | Independent normal Flash/RAM increase |
| p53-snes-checksum-string-gate |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p53-pce-menu-format | -20 | 0 | -20 | 0 |  |  | rejected | Independent speed guard requires review |
| p53-auto-submenu-table | -20 | 0 | -12 | 0 | -20 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-selected-filesize-store | -4 | 0 | -4 | 0 |  |  | rejected | Independent speed guard requires review |
| p53-sv-progress-complete | -32 | 0 | -32 | 0 | -32 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-sd-browser-outline | -286 | 0 | -278 | 0 | -286 | 0 | adopted | All required profile size and protected instruction guards passed |
| p53-snes-master-clock-call | -10 | 0 | -10 | 0 | -10 | 0 | rejected | extra-FLASH-FLASH8-GBX-SNES-HW3: Flash/RAM policy rejected (22 / 0 B relative to current) |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
| --- | --- | --- | ---: | ---: | --- |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p53-msx-existing-digits | HW3 | 234004/5144 (current) | 233874/5144 | -130/0 | ok | ok |  |
| p53-msx-existing-digits | HW5 | 219642/5156 (current) | 219512/5156 | -130/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172202/4791 (current) | 172202/4791 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164126/4801 (current) | 164126/4801 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-GBX-HW3 | 147324/4715 (current) | 147324/4715 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-GBX-HW5 | 140164/4727 (current) | 140164/4727 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-GBX-SFM-SNES-HW3 | 167202/4772 (current) | 167202/4772 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH-GBX-SFM-SNES-HW5 | 159038/4782 (current) | 159038/4782 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH16-FLASH8-GBX-HW3 | 144184/4605 (current) | 144184/4605 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH16-FLASH8-GBX-HW5 | 137116/4617 (current) | 137116/4617 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH8-GBX-HW3 | 139430/4601 (current) | 139430/4601 | 0/0 | ok | ok |  |
| p53-msx-existing-digits | extra-FLASH8-GBX-HW5 | 132468/4613 (current) | 132468/4613 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | HW3 | 233722/5144 (current) | 233698/5144 | -24/0 | ok | ok |  |
| p53-n64-sram-span-shift | HW5 | 219360/5156 (current) | 219336/5156 | -24/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172104/4791 (current) | 172104/4791 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164024/4801 (current) | 164024/4801 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-GBX-HW3 | 147226/4715 (current) | 147226/4715 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-GBX-HW5 | 140066/4727 (current) | 140066/4727 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-GBX-SFM-SNES-HW3 | 167104/4772 (current) | 167104/4772 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH-GBX-SFM-SNES-HW5 | 158940/4782 (current) | 158940/4782 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH16-FLASH8-GBX-HW3 | 144086/4605 (current) | 144086/4605 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH16-FLASH8-GBX-HW5 | 137018/4617 (current) | 137018/4617 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH8-GBX-HW3 | 139332/4601 (current) | 139332/4601 | 0/0 | ok | ok |  |
| p53-n64-sram-span-shift | extra-FLASH8-GBX-HW5 | 132370/4613 (current) | 132370/4613 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | HW3 | 233678/5144 (current) | 233662/5144 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | HW5 | 219324/5156 (current) | 219308/5156 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172084/4791 (current) | 172068/4791 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164012/4801 (current) | 163996/4801 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-GBX-HW3 | 147206/4715 (current) | 147206/4715 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-GBX-HW5 | 140054/4727 (current) | 140054/4727 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-GBX-SFM-SNES-HW3 | 167084/4772 (current) | 167068/4772 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH-GBX-SFM-SNES-HW5 | 158928/4782 (current) | 158912/4782 | -16/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH16-FLASH8-GBX-HW3 | 144066/4605 (current) | 144066/4605 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH16-FLASH8-GBX-HW5 | 137006/4617 (current) | 137006/4617 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH8-GBX-HW3 | 139312/4601 (current) | 139312/4601 | 0/0 | ok | ok |  |
| p53-snes-sa1-count-shift | extra-FLASH8-GBX-HW5 | 132358/4613 (current) | 132358/4613 | 0/0 | ok | ok |  |
| p53-browser-hash-outline | HW3 | 233874/5144 (current) | 233754/5144 | -120/0 | ok | ok |  |
| p53-browser-hash-outline | HW5 | 219512/5156 (current) | 219392/5156 | -120/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172202/4791 (current) | 172104/4791 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164126/4801 (current) | 164024/4801 | -102/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-GBX-HW3 | 147324/4715 (current) | 147226/4715 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-GBX-HW5 | 140164/4727 (current) | 140066/4727 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-GBX-SFM-SNES-HW3 | 167202/4772 (current) | 167104/4772 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH-GBX-SFM-SNES-HW5 | 159038/4782 (current) | 158940/4782 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH16-FLASH8-GBX-HW3 | 144184/4605 (current) | 144086/4605 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH16-FLASH8-GBX-HW5 | 137116/4617 (current) | 137018/4617 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH8-GBX-HW3 | 139430/4601 (current) | 139332/4601 | -98/0 | ok | ok |  |
| p53-browser-hash-outline | extra-FLASH8-GBX-HW5 | 132468/4613 (current) | 132370/4613 | -98/0 | ok | ok |  |
| p53-auto-submenu-table | HW3 | 233698/5144 (current) | 233678/5144 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | HW5 | 219336/5156 (current) | 219324/5156 | -12/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172104/4791 (current) | 172084/4791 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164024/4801 (current) | 164012/4801 | -12/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-GBX-HW3 | 147226/4715 (current) | 147206/4715 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-GBX-HW5 | 140066/4727 (current) | 140054/4727 | -12/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-GBX-SFM-SNES-HW3 | 167104/4772 (current) | 167084/4772 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH-GBX-SFM-SNES-HW5 | 158940/4782 (current) | 158928/4782 | -12/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH16-FLASH8-GBX-HW3 | 144086/4605 (current) | 144066/4605 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH16-FLASH8-GBX-HW5 | 137018/4617 (current) | 137006/4617 | -12/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH8-GBX-HW3 | 139332/4601 (current) | 139312/4601 | -20/0 | ok | ok |  |
| p53-auto-submenu-table | extra-FLASH8-GBX-HW5 | 132370/4613 (current) | 132358/4613 | -12/0 | ok | ok |  |
| p53-sv-progress-complete | HW3 | 233754/5144 (current) | 233722/5144 | -32/0 | ok | ok |  |
| p53-sv-progress-complete | HW5 | 219392/5156 (current) | 219360/5156 | -32/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172104/4791 (current) | 172104/4791 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164024/4801 (current) | 164024/4801 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-GBX-HW3 | 147226/4715 (current) | 147226/4715 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-GBX-HW5 | 140066/4727 (current) | 140066/4727 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-GBX-SFM-SNES-HW3 | 167104/4772 (current) | 167104/4772 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH-GBX-SFM-SNES-HW5 | 158940/4782 (current) | 158940/4782 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH16-FLASH8-GBX-HW3 | 144086/4605 (current) | 144086/4605 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH16-FLASH8-GBX-HW5 | 137018/4617 (current) | 137018/4617 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH8-GBX-HW3 | 139332/4601 (current) | 139332/4601 | 0/0 | ok | ok |  |
| p53-sv-progress-complete | extra-FLASH8-GBX-HW5 | 132370/4613 (current) | 132370/4613 | 0/0 | ok | ok |  |
| p53-sd-browser-outline | HW3 | 234290/5144 (current) | 234004/5144 | -286/0 | ok | ok |  |
| p53-sd-browser-outline | HW5 | 219920/5156 (current) | 219642/5156 | -278/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172286/4791 (current) | 172202/4791 | -84/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-FLASH8-GBX-SNES-HW5 | 164210/4801 (current) | 164126/4801 | -84/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-GBX-HW3 | 147406/4715 (current) | 147324/4715 | -82/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-GBX-HW5 | 140246/4727 (current) | 140164/4727 | -82/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-GBX-SFM-SNES-HW3 | 167286/4772 (current) | 167202/4772 | -84/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH-GBX-SFM-SNES-HW5 | 159120/4782 (current) | 159038/4782 | -82/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH16-FLASH8-GBX-HW3 | 144268/4605 (current) | 144184/4605 | -84/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH16-FLASH8-GBX-HW5 | 137194/4617 (current) | 137116/4617 | -78/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH8-GBX-HW3 | 139514/4601 (current) | 139430/4601 | -84/0 | ok | ok |  |
| p53-sd-browser-outline | extra-FLASH8-GBX-HW5 | 132546/4613 (current) | 132468/4613 | -78/0 | ok | ok |  |
| p53-snes-master-clock-call | HW3 | 233662/5144 (current) | 233652/5144 | -10/0 | ok | ok |  |
| p53-snes-master-clock-call | HW5 | 219308/5156 (current) | 219298/5156 | -10/0 | ok | ok |  |
| p53-snes-master-clock-call | extra-FLASH-FLASH8-GBX-SNES-HW3 | 172068/4791 (current) | 172090/4791 | 22/0 | ok | rejected | Flash/RAM policy rejected (22 / 0 B relative to current) |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 233662 | 5144 | -628 | 0 | ok |
| HW5 | 219308 | 5156 | -612 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW3 | 172068 | 4791 | -218 | 0 | ok |
| extra-FLASH-FLASH8-GBX-SNES-HW5 | 163996 | 4801 | -214 | 0 | ok |
| extra-FLASH-GBX-HW3 | 147206 | 4715 | -200 | 0 | ok |
| extra-FLASH-GBX-HW5 | 140054 | 4727 | -192 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW3 | 167068 | 4772 | -218 | 0 | ok |
| extra-FLASH-GBX-SFM-SNES-HW5 | 158912 | 4782 | -208 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW3 | 144066 | 4605 | -202 | 0 | ok |
| extra-FLASH16-FLASH8-GBX-HW5 | 137006 | 4617 | -188 | 0 | ok |
| extra-FLASH8-GBX-HW3 | 139312 | 4601 | -202 | 0 | ok |
| extra-FLASH8-GBX-HW5 | 132358 | 4613 | -188 | 0 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
