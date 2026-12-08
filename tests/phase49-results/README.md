# Protected FAST integration

Request: phase49
Profile: fast15-v1-gba1-none

Firmware commit: 89d2abe06e6a388d2bc88eebfcd5bc57e4ce3aa7
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48038214009

HW3 baseline: 235056 B Flash / 5144 B static RAM.
HW3 final: 234758 / 5144 B; delta -298 / 0 B.
HW5 baseline: 220686 / 5156 B.
HW5 final: 220402 / 5156 B; delta -284 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. HW3 requires at least one reduction and no increase; HW5 cannot increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | Independent Flash | Independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | --- | --- |
| p49-browser-row-copy | 48 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-db-select-shared-exit | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-sd-log-error-tail | -12 | 0 | -12 | 0 | adopted | All required profile size and protected instruction guards passed |
| p49-sd-init-attempt-loop | -210 | 0 | -210 | 0 | adopted | All required profile size and protected instruction guards passed |
| p49-sd-browser-copy-cleanup | 30 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-gba-db-id-read | 30 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-gba-save-caption-call | 8 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-gb-save-size-label-table | -24 | 0 | -24 | 0 | adopted | All required profile size and protected instruction guards passed |
| p49-gb-cgb-header-condition | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-md-eeprom-reject-tail | 0 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-md-cart-info-outline | 14 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-snes-cart-info-outline | 50 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-n64-db-terminated-field | -24 | 0 | -24 | 0 | adopted | All required profile size and protected instruction guards passed |
| p49-msx-setting-validation | -16 | 0 | -16 | 0 | adopted | All required profile size and protected instruction guards passed |
| p49-sfm-game-code-index | 54 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p49-ngp-header-byte-indices | -12 | 0 | -12 | 0 | adopted | All required profile size and protected instruction guards passed |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p49-sd-log-error-tail | HW3 | 234770/5144 (current) | 234758/5144 | -12/0 | ok | ok |  |
| p49-sd-log-error-tail | HW5 | 220414/5156 (current) | 220402/5156 | -12/0 | ok | ok |  |
| p49-sd-init-attempt-loop | HW3 | 235056/5144 (current) | 234846/5144 | -210/0 | ok | ok |  |
| p49-sd-init-attempt-loop | HW5 | 220686/5156 (current) | 220480/5156 | -206/0 | ok | ok |  |
| p49-gb-save-size-label-table | HW3 | 234846/5144 (current) | 234822/5144 | -24/0 | ok | ok |  |
| p49-gb-save-size-label-table | HW5 | 220480/5156 (current) | 220466/5156 | -14/0 | ok | ok |  |
| p49-n64-db-terminated-field | HW3 | 234822/5144 (current) | 234798/5144 | -24/0 | ok | ok |  |
| p49-n64-db-terminated-field | HW5 | 220466/5156 (current) | 220442/5156 | -24/0 | ok | ok |  |
| p49-msx-setting-validation | HW3 | 234798/5144 (current) | 234782/5144 | -16/0 | ok | ok |  |
| p49-msx-setting-validation | HW5 | 220442/5156 (current) | 220426/5156 | -16/0 | ok | ok |  |
| p49-ngp-header-byte-indices | HW3 | 234782/5144 (current) | 234770/5144 | -12/0 | ok | ok |  |
| p49-ngp-header-byte-indices | HW5 | 220426/5156 (current) | 220414/5156 | -12/0 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Guard |
| --- | ---: | ---: | --- |
| HW3 | 234758 | 5144 | ok |
| HW5 | 220402 | 5156 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
