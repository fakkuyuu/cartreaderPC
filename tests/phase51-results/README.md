# Protected FAST integration

Request: phase51
Profile: fast15-v1-gba1-none

Firmware commit: cfa4144ce59abc14b52e469786bd65cd132a18e3
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48072870687

HW3 baseline: 234314 B Flash / 5144 B static RAM.
HW3 final: 234290 / 5144 B; delta -24 / 0 B.
HW5 baseline: 219944 / 5156 B.
HW5 final: 219920 / 5156 B; delta -24 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. HW3 requires at least one reduction and no increase; HW5 cannot increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p51-gbm-erase-preflight | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-gbm-hidden-mapping-entry | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-gbm-flash-id-prefix | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-np-saved-message | 4 | 0 | 4 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-core-display-tail-reuse | -24 | 0 | -24 | 0 | -24 | 0 | adopted | All required profile size and protected instruction guards passed |
| p51-alphabet-wait-panel | 4 | 0 | 4 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-pce-flash-command-entry | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-nes-flash-unsupported-prefix | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-md-cfi-chip-record | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-md-program-image-open | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-np-erase-warning | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-gbm-output-directory-setup | 6 | 0 | 2 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-sfm-hirom-switch-status | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-repro-id-size-report | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-cfi-reset-prompt | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p51-gbm-direct-write-unlock | 0 | 0 | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p51-core-display-tail-reuse | HW3 | 234314/5144 (current) | 234290/5144 | -24/0 | ok | ok |  |
| p51-core-display-tail-reuse | HW5 | 219944/5156 (current) | 219920/5156 | -24/0 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Guard |
| --- | ---: | ---: | --- |
| HW3 | 234290 | 5144 | ok |
| HW5 | 219920 | 5156 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
