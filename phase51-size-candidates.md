# Phase 51 protected FAST candidates

Base: `ee6d30c895811ee1cc686f21e3bbd6809ed30e22` (phase 50 measured final firmware).

HW3: 234314 B Flash / 5144 B RAM. HW5: 219944 B Flash / 5156 B RAM.

| Candidate | Change | Commit |
|---|---|---|
| p51-gbm-erase-preflight | Share identical enable-write, sector-unprotect and busy-poll sequence; preserve all commands and polling. | `0d7921b829862d17412b07d051841b2ed323e2ff` |
| p51-gbm-hidden-mapping-entry | Share exact seven-write hidden mapping entry; retain bank selection and order. | `60b216fa52ebfdd9738b00ddf7f1fe72e9bdfca0` |
| p51-gbm-flash-id-prefix | Hoist identical ID display before success/failure branch while preserving display order and reset/error paths. | `50fe958c3fba593dfc17e406f2add2fefa7de32e` |
| p51-np-saved-message | Share exact saved-to-NP label and existing filename presenter at three sites; no storage changes. | `f36ae781b6ff0c2043caca75aaf388a79e69ce38` |
| p51-core-display-tail-reuse | Reuse existing exact done and file-path display tails inside three common helpers; retain captions and close order. | `be6a9a9dcde72fa58d2e7b1fd0ca3cd3d484fb35` |
| p51-alphabet-wait-panel | Factor two identical clear/please-wait/update blocks; keep both selection paths. | `de46c7d62f7e9b9973aa69d3d0f608f84c28b88c` |
| p51-pce-flash-command-entry | Share three non-payload flash-mode and command preambles with the original 90/F0/80 command values and delays. | `27d05d315b2084229c2a615c626c8c0ac197e335` |
| p51-nes-flash-unsupported-prefix | Share identical unsupported cartridge screen prefix; keep mapper-specific suffix and confirmation paths. | `b55b1b069c1242a737377576d438b28db711bb11` |
| p51-md-cfi-chip-record | Share CFI chip count, capacity assignment and report prefix; preserve capacity values and suffixes. | `5f74f15b4cf112a9e8d0b73c6efc73c40773bbb1` |
| p51-md-program-image-open | Share path, flashing caption, successful open and file size setup; retain error branches and flash loops. | `dc8ec780c2851a48e14d1fd8ea483bd83d21d0fc` |
| p51-np-erase-warning | Share three identical NP erase warning text blocks, preserving extra newlines and confirmation. | `048df1c75e1d7871d2c71bc46a5fe6d60c1cd259` |
| p51-gbm-output-directory-setup | Share whole output-directory and EEPROM setup with extension parameter, not the previously rejected single filename conversion; preserve filesystem order. | `dbd5490a021e642705fca9ddf9fcfa03d78afc2f` |
| p51-sfm-hirom-switch-status | Share full HiROM switch and success status, not the old OK-only change; preserve return-dependent control flow. | `f84b1be9091aa9234cac768981bed929f773956a` |
| p51-repro-id-size-report | Share exact flash ID and MiB report; keep each caller's size conversion and output order. | `a5ffe31aea6466170b2dc92f50a7a596022f1282` |
| p51-cfi-reset-prompt | Share exact CFI confirmation, display wait and reset tail, without inserting a new blank line. | `4a479f9aa4715e314609d081ccafa46357a70a48` |
| p51-gbm-direct-write-unlock | Share direct six-write prelude with final 40/E0 command parameter; keep busy polling and payload loops unchanged. | `3d7a0b22fdad15213e69d26472718bc831162429` |

Only the dedicated FAST workflow is triggered on its control branch. Expected guard rejections retain their reports without leaking the last native process exit code into the runner; real build failures remain errors. Independent HW3/HW5 measurements, cumulative acceptance, regression parity and final publication remain automated. No actual hardware verification is claimed.
