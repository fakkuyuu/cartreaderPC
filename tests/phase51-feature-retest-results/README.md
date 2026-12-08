# Protected FAST integration

Request: phase51-feature-retest
Profile: fast15-v1-gba1-none

Firmware commit: cfa4144ce59abc14b52e469786bd65cd132a18e3
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48077986271

HW3 baseline: 234290 B Flash / 5144 B static RAM.
HW3 final: 234290 / 5144 B; delta 0 / 0 B.
HW5 baseline: 219920 / 5156 B.
HW5 final: 219920 / 5156 B; delta 0 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. At least one normal or optional HW3 profile must decrease; no measured normal or optional HW3/HW5 profile may increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p51x-gbm-erase-preflight |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-gbm-hidden-mapping-entry |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-gbm-flash-id-prefix |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-pce-flash-command-entry |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-nes-flash-unsupported-prefix |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-md-cfi-chip-record |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-md-program-image-open |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-sfm-hirom-switch-status |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-gbm-direct-write-unlock |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-np-erase-warning |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-repro-id-size-report |  |  |  |  |  |  | rejected | Independent measurement did not succeed |
| p51x-cfi-reset-prompt |  |  |  |  |  |  | rejected | Independent measurement did not succeed |

## Independent optional-feature measurements

| Candidate | Feature profile | Board | Flash delta B | RAM delta B | Guard |
| --- | --- | --- | ---: | ---: | --- |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |

## Final rebuilds

| Profile | Flash | RAM | Flash delta from round base | RAM delta from round base | Guard |
| --- | ---: | ---: | ---: | ---: | --- |
| HW3 | 234290 | 5144 | 0 | 0 | ok |
| HW5 | 219920 | 5156 | 0 | 0 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
