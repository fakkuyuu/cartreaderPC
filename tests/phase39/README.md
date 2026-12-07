# Phase 39: isolate Phase 38 size regression

Baseline Phase 37: 7e24922cfdf93163fbc406984f0c0e18c7cfafa7, HW3 194066 B Flash / 4934 B static RAM.
Phase 38: d4a6844389ed04463353a4442359b185a4125fec, HW3 194298 / 4926 B. The branch tip is a provisional Phase 37 + revised candidates 13/14/15, not an adopted winner. Phase 37 includes the existing PC SD Auto / BootDump tool changes. No Config.h, PC EXE, FASTCRC, SD hot-path or 2M transfer changes are intended. No Actions; use Codex's existing local build profiles.

Prepare independent worktrees from a checkout of this branch using new destinations, e.g.
```powershell
powershell -ExecutionPolicy Bypass -File tests/phase39/prepare.ps1 baseline37 C:/temp/oscr-p39-base37
powershell -ExecutionPolicy Bypass -File tests/phase39/prepare.ps1 baseline38 C:/temp/oscr-p39-base38
powershell -ExecutionPolicy Bypass -File tests/phase39/prepare.ps1 13-nes-fixed-stride C:/temp/oscr-p39-c13
```
Use each candidate ID in manifest.json. The patches preserve source CRLF; use the script's git apply check. If local checkout settings changed the source EOL, create a clean worktree with the blob's original CRLF; do not weaken context validation. Do not apply patches cumulatively without reviewing overlaps.

| ID | Scope |
|---|---|
| 01-db-suffix | Original PROGMEM extension table |
| 02-rom-folder | Original cached ROM-folder predicate |
| 03-print | Original decimal forwarding |
| 04-println | Original numeric println helper |
| 05-nes-conflict | Original sticky bus-conflict helper |
| 06-nes-mapper37 | Original Mapper 37 boundaries |
| 07-nes-outer | Original MMC3 outer-register helpers |
| 08-nes-masked | Original masked data-selected loops |
| 09-nes-stride | Original generic runtime stride |
| 10-pc-header | Original full header helper |
| 11-root-path | Original shared root path helper |
| 12-sd-init | Original SD initialization success tail |
| 13-nes-fixed-stride | Revised fixed stride-two/32KiB loop with five arguments; old stride-one unchanged |
| 14-nes-outer-local | Revised Mapper 997 local value without out-of-line write helpers |
| 15-pc-header-bytes | Revised three-argument timed byte/CRC helper with original validation at callers |
| 16-revised-combined | Combined provisional revised candidate 13+14+15 |

01-12 are forensic isolation of the Phase 38 edits, not new ledger entries. 13-15 are redesigned implementations. 16 is their provisional combination. The candidate ledger was read (1183 entries); the related R125/R127 rejections are noted in the manifest. Re-measure the exact Phase 37/38 baselines and every variant using the same AVR compiler, flags, SdFat, hardware and enabled modules. Preserve the active HW3 configuration; do not publish local testing Config.h. Measure Flash (.text+.data) and static RAM (.data+.bss), save ELF/map and compare avr-nm -S --size-sort and avr-objdump -d, including LTO symbols, caller argument setup, register save/restore and changes in the original stride-one callers. Measure HW5 for finalists.

Only retain independently measured improvements and remeasure each cumulative integration. Aim for Flash <=194066 B and RAM <=4934 B (prefer <=4926 B), with a longer-term target below 193000 B. Do not automatically accept a Flash/RAM tradeoff. Re-run previous mock/regression tests; test the actual affected NES mappers, PC connection/control, SD initialization, PC/SD ROM saves with CRC, SD Auto and FAST/NORMAL. Preserve the prior measured GBA SD 450.5 and PC 186.3 KiB/s and MD SD 366.5 KiB/s under identical conditions. Do not automatically flash the provisional build.

Preparation checks: all original Phase 38 hunks reconstructed the three Phase 38 source files from Phase 37 exactly after CRLF normalization; every candidate's source context was validated against Phase 37. AVR build, size, mock tests and hardware behavior are NOT verified here. No firmware or EXE upload.
