# Phase 41 protected FAST integration

Firmware commit: 0b38f7f9db0c68570d5a9f91ad02924eba37706c
Run: https://github.com/fakkuyuu/cartreaderPC/actions/runs/47768341431

HW3 baseline: 193872 B Flash / 4934 B static RAM.
HW3 final: 193386 / 4916 B; delta -486 / -18 B.
HW5 baseline: 184606 / 4946 B.
HW5 final: 184102 / 4928 B; delta -504 / -18 B.

Every trial must pass HW3 and HW5 before the accepted commit or profile sizes advance. HW3 requires at least one reduction and no increase; HW5 cannot increase from the current accepted profile. If the controller-state candidate is present, enabled-controller HW3/HW5 must also remain no larger than their enabled baselines and pass the same instruction guard. A failed profile rejects only that trial and restores the previously accepted commit.

| Candidate | Independent Flash | Trial HW3 Flash | Decision | Reason |
| --- | ---: | ---: | --- | --- |
| p41-gb-mapper-direct-labels | 14 |  | rejected | Independent Flash/RAM policy rejected |
| p41-md-size-byte-match | 6 |  | rejected | Independent Flash/RAM policy rejected |
| p41-gba-save-flash-write-verify | -24 | -24 | rejected | HW5: Flash/RAM policy rejected (204 / 0 B relative to current); Protected instruction guard: review_required |
| p41-gba-header-error-outline | 30 |  | rejected | Independent Flash/RAM policy rejected |
| p41-n64-eeprom-page-setup | -22 | -22 | adopted | All required profile size and protected instruction guards passed |
| p41-n64-controller-state-guard | -112 | -112 | adopted | All required profile size and protected instruction guards passed |
| p41-snes-header-state-bytes | -200 | -200 | adopted | All required profile size and protected instruction guards passed |
| p41-snes-bank-arithmetic16 | -12 | -12 | adopted | All required profile size and protected instruction guards passed |
| p41-snes-db-decimal-loop | -80 | -80 | adopted | All required profile size and protected instruction guards passed |
| p41-snes-checksum-byte-complement | -28 | -28 | adopted | All required profile size and protected instruction guards passed |
| p41-nes-use-decoded-selection-header | -10 | -10 | adopted | All required profile size and protected instruction guards passed |
| p41-core-selftest-pin-groups | -10 | -10 | adopted | All required profile size and protected instruction guards passed |
| p41-core-flash-log-prefix | 4 |  | rejected | Independent Flash/RAM policy rejected |
| p41-pc-metadata-size-copy | -8 | -8 | adopted | All required profile size and protected instruction guards passed |
| p41-pc-directory-root-operation | -150 |  | rejected | Program "python.exe" ended with non-zero exit code: 1 (0x00000001). |
| p41-core-bounded-save-title-cursor | -4 | -4 | adopted | All required profile size and protected instruction guards passed |

## Per-profile trial evidence

| Candidate | Profile | Reference Flash/RAM | Measured Flash/RAM | Delta Flash/RAM | Guard | Status | Reason |
| --- | --- | ---: | ---: | ---: | --- | --- | --- |
| p41-gba-save-flash-write-verify | HW3 | 193452/4916 (current) | 193428/4916 | -24/0 | ok | ok |  |
| p41-gba-save-flash-write-verify | HW5 | 184172/4928 (current) | 184376/4928 | 204/0 | review_required | rejected | Flash/RAM policy rejected (204 / 0 B relative to current); Protected instruction guard: review_required |
| p41-n64-eeprom-page-setup | HW3 | 193452/4916 (current) | 193430/4916 | -22/0 | ok | ok |  |
| p41-n64-eeprom-page-setup | HW5 | 184172/4928 (current) | 184148/4928 | -24/0 | ok | ok |  |
| p41-n64-eeprom-page-setup | controller-HW3 | 203086/5204 (baseline) | 202756/5202 | -330/-2 | ok | ok |  |
| p41-n64-eeprom-page-setup | controller-HW5 | 193646/5216 (baseline) | 193268/5214 | -378/-2 | ok | ok |  |
| p41-n64-controller-state-guard | HW3 | 193672/4932 (current) | 193560/4916 | -112/-16 | ok | ok |  |
| p41-n64-controller-state-guard | HW5 | 184382/4944 (current) | 184270/4928 | -112/-16 | ok | ok |  |
| p41-n64-controller-state-guard | controller-HW3 | 203086/5204 (baseline) | 202886/5202 | -200/-2 | ok | ok |  |
| p41-n64-controller-state-guard | controller-HW5 | 193646/5216 (baseline) | 193404/5214 | -242/-2 | ok | ok |  |
| p41-snes-header-state-bytes | HW3 | 193872/4934 (current) | 193672/4932 | -200/-2 | ok | ok |  |
| p41-snes-header-state-bytes | HW5 | 184606/4946 (current) | 184382/4944 | -224/-2 | ok | ok |  |
| p41-snes-bank-arithmetic16 | HW3 | 193430/4916 (current) | 193418/4916 | -12/0 | ok | ok |  |
| p41-snes-bank-arithmetic16 | HW5 | 184148/4928 (current) | 184134/4928 | -14/0 | ok | ok |  |
| p41-snes-bank-arithmetic16 | controller-HW3 | 203086/5204 (baseline) | 202744/5202 | -342/-2 | ok | ok |  |
| p41-snes-bank-arithmetic16 | controller-HW5 | 193646/5216 (baseline) | 193256/5214 | -390/-2 | ok | ok |  |
| p41-snes-db-decimal-loop | HW3 | 193560/4916 (current) | 193480/4916 | -80/0 | ok | ok |  |
| p41-snes-db-decimal-loop | HW5 | 184270/4928 (current) | 184200/4928 | -70/0 | ok | ok |  |
| p41-snes-db-decimal-loop | controller-HW3 | 203086/5204 (baseline) | 202806/5202 | -280/-2 | ok | ok |  |
| p41-snes-db-decimal-loop | controller-HW5 | 193646/5216 (baseline) | 193322/5214 | -324/-2 | ok | ok |  |
| p41-snes-checksum-byte-complement | HW3 | 193480/4916 (current) | 193452/4916 | -28/0 | ok | ok |  |
| p41-snes-checksum-byte-complement | HW5 | 184200/4928 (current) | 184172/4928 | -28/0 | ok | ok |  |
| p41-snes-checksum-byte-complement | controller-HW3 | 203086/5204 (baseline) | 202778/5202 | -308/-2 | ok | ok |  |
| p41-snes-checksum-byte-complement | controller-HW5 | 193646/5216 (baseline) | 193290/5214 | -356/-2 | ok | ok |  |
| p41-nes-use-decoded-selection-header | HW3 | 193408/4916 (current) | 193398/4916 | -10/0 | ok | ok |  |
| p41-nes-use-decoded-selection-header | HW5 | 184124/4928 (current) | 184114/4928 | -10/0 | ok | ok |  |
| p41-nes-use-decoded-selection-header | controller-HW3 | 203086/5204 (baseline) | 202724/5202 | -362/-2 | ok | ok |  |
| p41-nes-use-decoded-selection-header | controller-HW5 | 193646/5216 (baseline) | 193236/5214 | -410/-2 | ok | ok |  |
| p41-core-selftest-pin-groups | HW3 | 193418/4916 (current) | 193408/4916 | -10/0 | ok | ok |  |
| p41-core-selftest-pin-groups | HW5 | 184134/4928 (current) | 184124/4928 | -10/0 | ok | ok |  |
| p41-core-selftest-pin-groups | controller-HW3 | 203086/5204 (baseline) | 202734/5202 | -352/-2 | ok | ok |  |
| p41-core-selftest-pin-groups | controller-HW5 | 193646/5216 (baseline) | 193246/5214 | -400/-2 | ok | ok |  |
| p41-pc-metadata-size-copy | HW3 | 193398/4916 (current) | 193390/4916 | -8/0 | ok | ok |  |
| p41-pc-metadata-size-copy | HW5 | 184114/4928 (current) | 184106/4928 | -8/0 | ok | ok |  |
| p41-pc-metadata-size-copy | controller-HW3 | 203086/5204 (baseline) | 202716/5202 | -370/-2 | ok | ok |  |
| p41-pc-metadata-size-copy | controller-HW5 | 193646/5216 (baseline) | 193228/5214 | -418/-2 | ok | ok |  |
| p41-core-bounded-save-title-cursor | HW3 | 193390/4916 (current) | 193386/4916 | -4/0 | ok | ok |  |
| p41-core-bounded-save-title-cursor | HW5 | 184106/4928 (current) | 184102/4928 | -4/0 | ok | ok |  |
| p41-core-bounded-save-title-cursor | controller-HW3 | 203086/5204 (baseline) | 202712/5202 | -374/-2 | ok | ok |  |
| p41-core-bounded-save-title-cursor | controller-HW5 | 193646/5216 (baseline) | 193224/5214 | -422/-2 | ok | ok |  |

## Final rebuilds

| Profile | Flash | RAM | Guard |
| --- | ---: | ---: | --- |
| HW3 | 193386 | 4916 | ok |
| HW5 | 184102 | 4928 | ok |
| controller-HW3 | 202712 | 5202 | ok |
| controller-HW5 | 193224 | 5214 | ok |

Every final profile is rebuilt and must reproduce its accepted Flash/RAM, HEX and Config hash before publication.

All adopted candidates passed the conservative protected-source and linked-instruction checks. The selected branch is published only after PC regression parity and the existing SD host tests pass. Physical cartridge/SD timing and actual throughput remain untested.

Companion PC SD Auto/BootDump tool: existing 7e24922c version; no PC tool changes. ELF, HEX, map, size reports and disassembly are attached to the Actions run.
