# Protected FAST integration

Request: phase53-fast14-recheck
Profile: fast14-v1-gba1-none

Firmware commit: 264575791b65eae359ee15e39115f38e8a4166ea
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48238722053

HW3 baseline: 233244 B Flash / 5118 B static RAM.
HW3 final: 232722 / 5116 B; delta -522 / -2 B.
HW5 baseline: 218846 / 5130 B.
HW5 final: 218324 / 5128 B; delta -522 / -2 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal HW3/HW5 or RAM profile may increase; optional Flash growth is prohibited except the explicitly authorized, run-scoped Phase 52 allowance (up to 4 B for the three named menu candidates in extra-FLASH8-GBX). If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p53-bounded-hex-fast14 | -522 | -2 | -522 | -2 | -522 | -2 | adopted | All required profile size and protected instruction guards passed |
| fast14-initial-db-combined |  |  |  |  |  |  | measurement_only | Combined recognition experiment is measured separately; no automatic adoption before reviewed guards and hardware checks |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
| --- | --- | --- | ---: | ---: | --- |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p53-bounded-hex-fast14 | HW3 | 233244/5118 (current) | 232722/5116 | -522/-2 | ok | ok |  |
| p53-bounded-hex-fast14 | HW5 | 218846/5130 (current) | 218324/5128 | -522/-2 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 232722 | 5116 | -522 | -2 | ok |
| HW5 | 218324 | 5128 | -522 | -2 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
