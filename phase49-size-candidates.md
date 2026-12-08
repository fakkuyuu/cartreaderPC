# Phase 49 — 16 independent FAST firmware candidates

Base: `10f4a86ddde1a55d555ce26808d8d57fc270e26e` (Phase 48). Actions reference run [48034041123](https://github.com/fakkuyuu/cartreaderPC/actions/runs/48034041123): HW3 235056 B Flash / 5144 B static RAM, HW5 220686 / 5156 B. Pinned profile `fast15-v1-gba1-none`. Local firmware size may differ; comparisons use the same Actions configuration. No core, profile, PC EXE, or speed configuration removed.

Every candidate is an independent source commit from the same base; source-level review only. Actual Flash/RAM deltas, duplicate-patch precheck, compilation, linked-instruction guards, cumulative admission, and regression parity are delegated to the existing workflow. Physical timing and cartridge tests are not yet verified. No edits to NES, PCE, WS, assembly speed kernels, or raw PC transfer loops. Shared menu/SD functions still require representative hardware retests.

| Candidate | Commit | Change |
|---|---|---|
| p49-browser-row-copy | `2ec51bd` | Bounded label copy replaces fixed percent-s formats; preserve directory slash, 19-character display limit, name hash and selection identity. |
| p49-db-select-shared-exit | `93d4247` | Share selected-record exit; preserve direct PC data callback, name callback, close and return order, navigation and parsed mapper data. |
| p49-sd-log-error-tail | `ae05943` | Share three log seek-and-error tails; retain successful SD log paths, error messages, sync, cache and close handling. |
| p49-sd-init-attempt-loop | `ed383cf` | Unify first and fallback initialization, preserving 50/4/1 MHz order and exact retry-only end/high/delay, ready fast path, success state and failure. |
| p49-sd-browser-copy-cleanup | `002dbf8` | Share cancellation and failed-copy cleanup; preserve close order, remove, diagnostics and return values; normal copy loop unchanged. |
| p49-gba-db-id-read | `356b303` | Share skip-nine and four ordered byte reads in search and selection, preserving EOF conversion and terminator. |
| p49-gba-save-caption-call | `61e92cf` | Select the original label before one print-and-wait call for each family; preserve chip IDs, unknown label, erase, verify and bank operations. |
| p49-gb-save-size-label-table | `e9fd826` | Five ordinary SRAM size labels in PROGMEM; retain MBC2/MBC7/TAMA5 and MBC6 special labels, suffix offsets and unknown values. |
| p49-gb-cgb-header-condition | `a5244c2` | Reuse the exact CGB flag decision in title and serial extraction; preserve filtering and title byte range for all header values. |
| p49-md-eeprom-reject-tail | `9570890` | Share mutually exclusive invalid EEPROM checks while retaining original conditional bus probes and all three state assignments. |
| p49-md-cart-info-outline | `fce1ab2` | Outline the original display block and pass bramCheck, retaining display/wait order and all pre-display operations. |
| p49-snes-cart-info-outline | `0fb06c1` | Outline original display block, preserving SA mapper state, wait and serial output; priming and header validation unchanged. |
| p49-n64-db-terminated-field | `c641e6b` | Share counted read and termination for CRC and size, retaining exact -1/short-read behavior, seek order and retry eligibility. |
| p49-msx-setting-validation | `d1a3a8a` | Share three byte validation and EEPROM reset paths; preserve all initial reads, limits, write addresses and ordering. |
| p49-sfm-game-code-index | `fcdd719` | Narrow bounded game metadata indices, reuse row base, remove redundant maximum check and loop four single-game code reads; preserve addresses, order and filter. |
| p49-ngp-header-byte-indices | `1641b18` | Byte counters for 28 and 17 byte header reads; preserve bus sequence, identification, signature and slash substitution. |

Only measured, non-increasing resource candidates with successful guard and cumulative builds are eligible; conflicts and failures remain explicit. No size predictions are reported as measurements.
