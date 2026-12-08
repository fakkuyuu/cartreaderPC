# FAST size measurement restart

This branch restores the previously used 16 independent candidates and cumulative acceptance workflow, using the protected phase41 measurement pipeline as the starting point. Firmware at phase48 (10f4a86d) is unchanged. Neither the old size-reduction-phase2 branch, speed experiment branches nor the upstream PR are modified.

## First run: calibration, NOT 16 candidate results

Reference physical HW3 builds reported by the user: phase46 236960 B Flash / 5138 B static RAM; phase47 236110 / 5138. Phase48 is not yet measured. Four possible profiles use the old 15-core selection, FLASH OFF, external SPI=3 globally including SdFat, verbose=1, SNES FASTCRC=1, GBA fixed FAST or selectable FAST/NORMAL, and default or none LTO partition. This profile selection is an inference, not a claim of knowing the user's exact local build settings. Only a unique match to both historical reference sizes allows the phase48 baseline to be produced. Mismatch or build failure blocks adoption; all calibration rows are retained in the Actions artifact. Phase47 and phase48 NES hardware parity are still pending.

The pinned V15.5 Portable archive, AVR GCC 15.2 and SdFat 2.3.0 are inherited from the existing tested phase41 build script. Same measurement profile is used for HW3/HW5, extracted Config.h copies only, not repository Config.h. No feature disabling to manufacture a size reduction.

## Next independent rounds

Use tests/phase49/request.json: mode=full, unique id, full calibrated base SHA, build_profile (matched profile), expected_base_flash and expected_base_ram from actual measurement, auto_integrate=true, acceptance_policy=flash_and_ram_nonincreasing_at_least_one_decreases. Submit 16 reviewed independent source commits, each direct child of the same base, on distinct remote branches. Candidate schema matches the existing ledger (id, head, target, functions, description, reviewed). Use fewer only for explicit recovery work. Do not change configuration or claim unmeasured size savings.

Precheck uses the existing shared candidate ledger; it rejects identical prior patches. Each candidate receives independent HW3 Flash and RAM deltas, then eligible candidates are remeasured cumulatively on HW3/HW5. Both resources may not increase; HW3 must improve at least one. Prior accepted state survives rejected/conflicting trials. Source and linked instruction guards preserve all SD assembly kernels (including PCE/WS), CRC table layout, PC fast paths and timing-related sources. NES, PCE and WS reader changes are temporarily prohibited while physical validation remains pending. PC regression parity and existing SD helper tests must pass before publishing a separate selected result branch. The phase45 PC EXE is unchanged. The workflow's measurement is not a hardware throughput test.

Workflow: .github/workflows/phase49-size.yml; requests: tests/phase49/request.json. Independent and cumulative reports include per-candidate Flash/RAM deltas and decisions, ELF, map, objdump and HEX in Actions artifacts. Historical candidate ledger remains shared and prior branches are preserved.

This is a restoration of the measurement infrastructure with an initial calibration request. No new 16-candidate round is submitted in the calibration request, and no whole-firmware measurement is claimed before Actions returns.

## Restart after run 48026868010

The initial calibration compiled successfully but no profile reproduced the local phase47 size. The closest profile, fast15-v1-gba1-none, measured phase47 at 236310/5144 B (local 236110/5138). Rather than retry an arbitrary local setting or falsely claim equality, explicitly use this already measured Actions profile. Require its previously recorded phase47 size to reproduce, measure phase46 and phase48 with precisely the same pinned configuration, and keep local and Actions sizes separate. Only the Actions baseline will be used for future independent/cumulative comparisons. Future full requests still require exact measured Actions baseline values and artifact identity. All local firmware, source configuration and speed guards are unchanged. No local identity or physical timing is claimed.
