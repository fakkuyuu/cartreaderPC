# Round 125 — size candidate submission

Baseline: `dfe5d975b8ebdaad0d226741f02541a78cce1793` (`hw3-flash-off`), Flash **190736 B**, static RAM **5098 B**.

Prior integration: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46873421464 (12/16 adopted, -558 B Flash, no RAM change). No active run before submission. All 16 candidate branches are direct children of the finalized base with one source-only commit each.

Review and precheck: 1,119 historical ledger entries, one historical patch ID missing; 16 distinct stable patch IDs, zero matches with recorded historical IDs and zero reused IDs. API patch-ID calculation checked against known historical multi-file ID, authoritative git-based precheck runs in Actions. All candidate refs and full SHAs verified. Arithmetic comparisons: CRC32 all 256 indices; GB cart-ID and MD BRAM all 65,536 pairs each; NES PRG bank-address formulas all 65,536 16-bit indices for each checked expression; NES PRG/CHR table values; SNES 65,536 progress counts; recognized MD SRAM base/wrap cases. Source-level review only, no local AVR build or hardware. 2M throughput and bus timing require hardware validation. Existing undefined short-title indexing and overlapping sprintf behavior are noted. No enabled module or compiler changes; no master changes or physical writes.

Acceptance: `bounded_flash_for_double_ram`, `auto_integrate=true`, `dry_run=false`. Target cumulative Flash reduction at least 300 B if feasible, not measured or guaranteed.

| Candidate | Full SHA | Stable patch ID |
| --- | --- | --- |
| r125-md-sram-final-geometry | `2f216848dbe6c424f65621292c38c03acc0f01f4` | `62725c091f4cc877aad1a577269c3306ebadeacc` |
| r125-crc32-full-byte-contribution | `0622f4a21e7e4fff9d2b638957170936bc0b1c04` | `25653f704f756faa46334deefb05298ad0fea215` |
| r125-nes-prg-zero-address-loops | `50b9e4113c216cbd18586b8791f5df4f70cb08f6` | `82fc42825f84512e2804c7ffe6df0ed5450ab154` |
| r125-gb-cartid-region-membership | `be0ffcc38454828bcfeb74a38d1dc6ed2ba262e6` | `eae888ff7d3c7bcc1ed7ecdc0bb9c23c33a5b173` |
| r125-md-bram-code-constant-size | `4722af467be7644d3bc0575a2b2a0019044a5ae2` | `e7ec36d4354ebd8c813376331738ba71bc88c2ea` |
| r125-nes-rom-size-formula | `31dd56c479d9fca342cd5862c450aa4b70fcedbb` | `7d47916b46a9985243aa9c9b7b3838c2ffbc444e` |
| r125-core-progress-cache-init | `34d049c3686cfda4e2e207d793191fbea49086dd` | `808bb0aeee870fa67a6a181791bae8899e93e321` |
| r125-pc-physical-init-success-tail | `b473f6e30e34637b0425c0039962bda0f271b50a` | `fa33dfefc31d619b8e4c807cf8ce36155aa4e3f8` |
| r125-nes-existing-write-dump16-pairs | `b224dfa2ccf6c7625b9c088a34268f7139c0dd67` | `6381b0cc8ea7f28372f527c765ab0d95321d32ac` |
| r125-sv-existing-selected-path-append | `09e5e2a2fb243c61b0417a25529705a0d64fe1db` | `e1f96761ca6e74a8d966d50d322aafdd46ed4dcf` |
| r125-snes-sfm-shared-checksum-string-gate | `e383dba96fd5270872a05fba128799a8d592a4d8` | `99d0b20cbbd270da2dc20233f734438b0adbc3dd` |
| r125-gb-gba-existing-close-done | `499ec42a4eaf442c2887459a66d7deea0a91053f` | `7ad7599ecac4ec73f2e18e4751f40adb3af58011` |
| r125-snes-rom-progress-word-count | `f7d4cc6d1a6d6e0cf28662ba3fc3d205f6cae7ce` | `7a1835d52d570d782371f12db549a301b39ad690` |
| r125-snes-sfm-shvc-prefix-pool | `b60da95fae4b2719da76383e04f0aa8e706444c5` | `b6d1e3d139d4fba15d7b8c1cb893700c877b3ffd` |
| r125-md-sram-header-address-reads | `861d4b5463a0d5dd616af36539e89ecfdd49fcfe` | `cc83653493788b80f86001edbf8ccc3068d2da8b` |
| r125-n64-buffered-cartid-copy | `91de62401592a6540cf9ff66f8bd261463e1f1e0` | `ba499f74aa0f239542328526f57916871037e68b` |

## Review rationale

### r125-md-sram-final-geometry
MD.ino: six SRAM geometry calculations

Unify six SRAM size/base calculations after original recognition branches. Preserve type, Psy-o-blade fix, unsupported/fatal paths, header reads and override mapping. Recognized bases and unsigned wrap cases checked; even base +1, odd +2, divide only non-BOTH. R110 grouped EEPROM settings, not SRAM geometry.

### r125-crc32-full-byte-contribution
Cart_Reader.ino, N64.ino: full-byte reflected CRC32 contribution

Use both nibbles directly and remove separate bit-7 correction including N64 arithmetic-only asm. All 256 contribution values compared against actual baseline. Keep seeds, byte order, bus reads, and NOPs; 2M/fast CRC throughput needs hardware. R124 retained separate bit-7 correction.

### r125-nes-prg-zero-address-loops
NES.ino: address-selected PRG bank loops

Share seven address-selected zero-data loops across mappers 200/212/201/202/214/225/255/227/242. Checked all 65,536 16-bit indices for each address formula, including OR masks. Keep counts, 16/32 KiB sizes, two-chip order and bus functions. R67 shared data-selected loops instead. Hardware timing pending.

### r125-gb-cartid-region-membership
GB.ino: cart ID letter classification

Replace two character-equality chains with flash-resident membership checks including explicit nonzero guard. All 65,536 byte pairs checked. Preserve title extraction, classification and output. Existing malformed short-title indexing remains outside defined behavior. R114/R116 targeted forbidden filename characters, not cart ID letters.

### r125-md-bram-code-constant-size
MD.ino: backup RAM detection and size

Compare matching low bytes once and select original 128/512 KiB constants. All 65,536 low-byte pairs checked. Preserve full bramCheck word for display and unchanged size on no match. Prior SRAM/EEPROM tables targeted different headers.

### r125-nes-rom-size-formula
NES.ino: PRG and CHR capacity table

Replace 14-word table with unsigned shift, preserving index offsets. All 14 CHR and 12 PRG entries match, including zero and maximum. Keep menus, bounds and EEPROM writes. R105 only overlaid tables. Out-of-range indices were already outside the table.

### r125-core-progress-cache-init
Cart_Reader.ino: progressbar reset/change initialization

Merge reset and total-change cache calculation. Keep previous reset, unit minimum, unsigned threshold arithmetic, bracket/star output and separate local display refresh. No per-byte bus or raw UART operations changed. Distinct from PC copy cadence.

### r125-pc-physical-init-success-tail
PcStorage.cpp: physical SD startup

Share successful SD initialization tail, trying original default then 4 MHz and 1 MHz only after failure. Preserve pin writes, delays, local.end, already-ready branch and failure return. R83 outlined setup caller, not success path.

### r125-nes-existing-write-dump16-pairs
NES.ino: eleven existing write/dump pairs

Reuse linked helper at eleven exact remaining pairs disjoint from address-loop edits. Preserve every address and byte conversion, preceding writes, loop bounds and dump base. R121 covered only three different sites.

### r125-sv-existing-selected-path-append
SV.ino: selected file paths

Reuse existing helper at two exact sprintf sites, preserving buffers, format, path and surrounding operations. R123 covered five other modules, not SV. Existing overlapping sprintf behavior is not newly introduced.

### r125-snes-sfm-shared-checksum-string-gate
SNES/SFM: pre-database checksum filter

Share identical string filter excluding 0000 and FFFF. Retain formatted checksum, strcmp short circuit, alt config lookup and final validity checks. R111 changed numeric gates; this keeps string comparison and does not cache values.

### r125-gb-gba-existing-close-done
GB/GBA: save read completion

Reuse linked closeAndShowDone for MBC7 and two GBA save read completions. Same close, Done line and display update, file writes, errors and bus order. R123 used this in WS/VB only.

### r125-snes-rom-progress-word-count
SNES.ino: bank progress count

Keep 16-bit completed-bank count and scale only for progress call. All 65,536 counts match original increments; same total/start/stop, GPIO, NOP, file writes and blink order. Earlier bank-reader trials shared loops, not state width.

### r125-snes-sfm-shvc-prefix-pool
SNES/SFM: SHVC fallback name prefix

Share exactly five flash-resident SHVC- bytes, replacing SFM stores and SNES private literal. Preserve byte 5 onward, fallback points, header reads and unknown name handling. R114 changed SNES cursor only.

### r125-md-sram-header-address-reads
MD.ino: four SRAM header word reads

Share identical four-word start/end reads only for three recognized SRAM types. Preserve expressions, order, unsupported types, Psy-o-blade fix and size/base computations. Distinct from R106 override table and r125 final geometry. Hardware timing pending.

### r125-n64-buffered-cartid-copy
N64.ino: buffered cart ID copy

Copy four already buffered bytes into distinct global array with memcpy; keep byte 4 untouched, header reads, CRC and name logic. R118 did this in GBA; N64 R115 targeted CRC1.

