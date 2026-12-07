# Phase 40 — independent AVR size candidates

Baseline: `8e2d3dbe5bd9956bad2edede8d400a0b6de7ea8f` (Phase 39 selected, HW3 193984 Flash / 4934 static RAM; HW5 184732 / 4946). [Phase 39 results](https://github.com/fakkuyuu/cartreaderPC/tree/7cb113c49e9b7e160d994f207b45bb4a8db76962/tests/phase39-results). Existing PC SD Auto/BootDump EXE: 7e24922c version.

Phase 39 results were read before implementation. Generic outlining frequently increased AVR Flash: NES conflict +102 B, MMC3 outer +64 B, control header +64 B, fixed-stride helper +28 B. Phase 40 avoids repeating these. The candidate ledger (1183 entries) was consulted by target/function/description; related history is in manifest.json. The exact patch-id precheck was not run. No ledger history is edited and no Actions are requested.

This branch is an **index of independent source commits**, not an integration. Its firmware tree is exactly the Phase 39 baseline. Each listed candidate is a separate commit whose single parent is the baseline; the index commit additionally anchors those commits as parents for fetch reachability. **Do not merge the index branch or treat its parents as an accepted cumulative result.** Fetch this branch, then build each listed SHA independently, not the index tip. If any source-level mistake is found, report it rather than silently fixing a candidate.

| ID | Source | Candidate commit |
|---|---|---|
| 01-nes-hex-validity | Check both decoded nibbles with one OR/range test; invalid pair still zero. | [77bb3322](https://github.com/fakkuyuu/cartreaderPC/commit/77bb332280d99df9b82337025609e22747dfdd13) |
| 02-core-hex-zero | Use existing unsigned-byte output for the hexadecimal padding zero; keep two output calls. | [a31c3cd7](https://github.com/fakkuyuu/cartreaderPC/commit/a31c3cd7fc30ba538dcb727b50b66c49d4c3e035) |
| 03-nes-byte-stride | Narrow only the adopted address-loop stride from word to byte; preserve other arguments and counters. | [f18db98b](https://github.com/fakkuyuu/cartreaderPC/commit/f18db98bf941d1d5aaa1071bcfdb00a452ffab2e) |
| 04-nes-ram-menu-value | Use existing numeric helper for Mapper 19 index 2 (128) rather than duplicate literal and branch. | [3a976747](https://github.com/fakkuyuu/cartreaderPC/commit/3a976747c2dd1db45478dd879f519769838ec838) |
| 05-nes-mmc6-signature | Compare START signature with accumulated difference; keep four ordered PRG reads and sticky MMC6 flag. | [bf3023ad](https://github.com/fakkuyuu/cartreaderPC/commit/bf3023ad62d9721f1d6c00fad395c9fcc23313be) |
| 06-gb-mapper-byte-range | Compare packed ninth bit and unsigned byte difference without constructing 16-bit range start. | [2fa077de](https://github.com/fakkuyuu/cartreaderPC/commit/2fa077de298df65a78294ba9f6f5fd57f236bf6c) |
| 07-gb-header-offset | Use bounded byte offsets in header read and checksum loop. | [a1501824](https://github.com/fakkuyuu/cartreaderPC/commit/a150182452d6b7976eff31377832a3df9f47f36a) |
| 08-gba-header-word-index | Use byte index in initial even-offset header read; logo checksum unchanged. | [e4850133](https://github.com/fakkuyuu/cartreaderPC/commit/e48501337f9457bc06678ffcbf9fcddc28b839c1) |
| 09-snes-db-line-cycle | Replace modulo three with increment/reset of bounded line state. | [0a298432](https://github.com/fakkuyuu/cartreaderPC/commit/0a298432f2ddadd62e4e2f9440b6c80d1fd1ed73) |
| 10-md-size-unit-compare | Gate aligned original size once, then compare byte-size units against existing table. | [55b15fa5](https://github.com/fakkuyuu/cartreaderPC/commit/55b15fa54b3bbcd715552ae230247b146a3bebed) |
| 11-md-manual-size | Reuse selected Mbit value for output instead of dividing expanded ROM byte size. | [7855cf71](https://github.com/fakkuyuu/cartreaderPC/commit/7855cf71ad7c87206d6f046b2f737b43d83c077d) |
| 12-md-header-next-word | Advance local word address instead of recalculating offset/2. | [12ad4af9](https://github.com/fakkuyuu/cartreaderPC/commit/12ad4af9950cda1b96ae5919d62617b988bdf62a) |
| 13-n64-fram-display | Select full existing caption then share display/update tail; preserve compatibility extra line and fatal unknown path. | [3400d9e8](https://github.com/fakkuyuu/cartreaderPC/commit/3400d9e8efb2877ed97bd73338c67f69b6e38b14) |
| 14-pc-record-sentinel | Single explicit sentinel branch for position and result; no wire protocol changes. | [b0a1117c](https://github.com/fakkuyuu/cartreaderPC/commit/b0a1117cdf6ef890f44de711b1209593002addb8) |
| 15-pc-physical-root-join | Reuse adopted root formatter for nonempty relative path from root; preserve other paths and capacities. | [93a5a58b](https://github.com/fakkuyuu/cartreaderPC/commit/93a5a58b852d61a2d058b63b566b977f83b675bd) |
| 16-core-pow-two-negative | Extend shared base-two bounded shift to unsigned magnitude of negative exponent; keep other-base generic loop. | [c6e585a7](https://github.com/fakkuyuu/cartreaderPC/commit/c6e585a7fae1bcb8e412bb47554f4ddd594354bd) |

## Local measurement only (Codex)

Use Windows Portable V15.5, AVR GCC 15.2, SdFat 2.3.0, SPI_DRIVER_SELECT=3, OPTION_VERBOSE_PROFILE=0, prior FAST settings, link --relax and map output. Keep exact previous HW3/HW5 module selections, toolchain, libraries and configuration. Do not overwrite the active user's test configuration. No Actions. Do not flash or integrate yet.

From this index checkout:
```powershell
powershell -ExecutionPolicy Bypass -File tests/phase40/prepare.ps1 baseline C:/temp/oscr-p40-base
powershell -ExecutionPolicy Bypass -File tests/phase40/prepare.ps1 01-nes-hex-validity C:/temp/oscr-p40-01
```
Use each candidate ID and unique directory. The manifest records the full immutable SHA; no patch application is required. Confirm baseline 193984/4934 before comparing. Record independent Flash (.text+.data), RAM (.data+.bss+.noinit), build status, .elf/.map, and symbol/disassembly differences versus baseline, including unexpected LTO changes. Export independent.csv, each candidate comparison and candidate SHA; publish the results on a separate results branch using [skip ci]. **Return measurements to the implementation chat before integration.** The implementation chat will select and cumulatively integrate, then ask Codex to build/retest each selected cumulative revision. Never adopt an unmeasured variant. No firmware upload at this stage.

Gate: prefer Flash reduction with static RAM <=4934; report RAM-only tradeoffs separately. Target below 193000 B (985 B further reduction needed), not guaranteed. No deterioration of FASTCRC/PC 2 Mbps or SD Auto. Save and compare all FASTCRC kernels and shared returns; confirm PC send-loop source and exact EXE compatibility. Run prior regression and actual hardware tests for final winners, especially NES mapper/MMC6, GB/GBA headers, MD metadata and save-size menus, N64 FlashRAM, SNES database, PC/SD paths. Some candidates touch header/mapper bus reads; their actual timing is not proven.

## Preparation validation

Source transformations matched unique baseline contexts. Bounded arithmetic/predicate models are noted in manifest.json; these are not compiled AVR tests. The core power helper model uses 16-bit wrap for historical undefined signed-overflow cases; reject if actual AVR regressions occur. All actual callers of readHeaderWords_MD have even counts 14/16/48; no new caller with 255 is intended. No FASTCRC assembly, ROM dump/2M stream loop, PC EXE, or Config.h edit intended. Actual AVR size, disassembly, existing tests and hardware remain unverified here.
