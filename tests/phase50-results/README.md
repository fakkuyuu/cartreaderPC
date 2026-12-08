# Protected FAST integration

Request: phase50
Profile: fast15-v1-gba1-none

Firmware commit: ee6d30c895811ee1cc686f21e3bbd6809ed30e22
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/48063860201

HW3 baseline: 234758 B Flash / 5144 B static RAM.
HW3 final: 234314 / 5144 B; delta -444 / 0 B.
HW5 baseline: 220402 / 5156 B.
HW5 final: 219944 / 5156 B; delta -458 / 0 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. HW3 requires at least one reduction and no increase; HW5 cannot increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | HW3 independent Flash | HW3 independent RAM | HW5 independent Flash | HW5 independent RAM | Trial HW3 Flash | Trial HW3 RAM | Decision | Reason |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- | --- |
| p50-folder-counter-commit | -294 | 0 | -294 | 0 | -294 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-save-verification-dispatch | -30 | 0 | -30 | 0 | -30 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-msx-size-announcement | 40 | 0 | 42 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-pak-address-crc-bits | 2 | 0 | 2 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-pak-block-error-total | 2 | 0 | 2 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-snes-addon-checksum-hex | -60 | -8 | -60 | -8 |  |  | rejected | Independent speed guard requires review |
| p50-sfm-single-game-code | 18 | 0 | 18 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-sfm-switch-settle | -20 | 0 | -20 | 0 | -20 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-vb-probe-address-units | -18 | 0 | -22 | 0 | -18 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-ngp-capacity-menu-units | -4 | 0 | -4 | 0 | -4 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-gb-mapper-label-windows | -2 | 0 | -12 | 0 | -2 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-gbm-numbered-rom-name | -40 | -6 | -30 | -6 |  |  | rejected | Independent speed guard requires review |
| p50-fixed-clock-pll-pair | -64 | 0 | -64 | 0 | -64 | 0 | adopted | All required profile size and protected instruction guards passed |
| p50-standalone-root-answer | 32 | 0 | 34 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-md-header-dword-reader | 80 | 0 | 80 | 0 |  |  | rejected | Independent Flash/RAM policy rejected |
| p50-sms-manual-size-units | -12 | 0 | -12 | 0 | -12 | 0 | adopted | All required profile size and protected instruction guards passed |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p50-folder-counter-commit | HW3 | 234758/5144 (current) | 234464/5144 | -294/0 | ok | ok |  |
| p50-folder-counter-commit | HW5 | 220402/5156 (current) | 220108/5156 | -294/0 | ok | ok |  |
| p50-save-verification-dispatch | HW3 | 234400/5144 (current) | 234370/5144 | -30/0 | ok | ok |  |
| p50-save-verification-dispatch | HW5 | 220044/5156 (current) | 220014/5156 | -30/0 | ok | ok |  |
| p50-sfm-switch-settle | HW3 | 234370/5144 (current) | 234350/5144 | -20/0 | ok | ok |  |
| p50-sfm-switch-settle | HW5 | 220014/5156 (current) | 219994/5156 | -20/0 | ok | ok |  |
| p50-vb-probe-address-units | HW3 | 234350/5144 (current) | 234332/5144 | -18/0 | ok | ok |  |
| p50-vb-probe-address-units | HW5 | 219994/5156 (current) | 219972/5156 | -22/0 | ok | ok |  |
| p50-ngp-capacity-menu-units | HW3 | 234320/5144 (current) | 234316/5144 | -4/0 | ok | ok |  |
| p50-ngp-capacity-menu-units | HW5 | 219960/5156 (current) | 219956/5156 | -4/0 | ok | ok |  |
| p50-gb-mapper-label-windows | HW3 | 234316/5144 (current) | 234314/5144 | -2/0 | ok | ok |  |
| p50-gb-mapper-label-windows | HW5 | 219956/5156 (current) | 219944/5156 | -12/0 | ok | ok |  |
| p50-fixed-clock-pll-pair | HW3 | 234464/5144 (current) | 234400/5144 | -64/0 | ok | ok |  |
| p50-fixed-clock-pll-pair | HW5 | 220108/5156 (current) | 220044/5156 | -64/0 | ok | ok |  |
| p50-sms-manual-size-units | HW3 | 234332/5144 (current) | 234320/5144 | -12/0 | ok | ok |  |
| p50-sms-manual-size-units | HW5 | 219972/5156 (current) | 219960/5156 | -12/0 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Guard |
| --- | ---: | ---: | --- |
| HW3 | 234314 | 5144 | ok |
| HW5 | 219944 | 5156 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC tool: retain the phase45 EXE; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
