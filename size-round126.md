# Round 126 — size candidate submission

Baseline: `f99ba99d915d8883d9b470e68a46731400457d68` (`hw3-flash-off`), Flash **190138 B**, static RAM **5098 B**.

Prior integration: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46883873399 (14/16 adopted, -598 B Flash, no RAM change, one pending conflict). No active run before submission. All 16 selected candidate branches are direct children of the finalized base with one source-only commit each. The MD pending conflict is semantically reapplied on top of the latest header-read change and included for remeasurement.

Review and precheck: 1,135 historical ledger entries, one historical patch ID missing; 16 distinct stable patch IDs, zero matches with recorded historical IDs and zero reused IDs. API patch-ID calculation checked against a known historical multi-file ID; authoritative git-based precheck runs in Actions. All selected refs and full SHAs verified. CRC32 representative state/index comparisons (1,024) and XOR algebra, 256 GB character predicates, 64 MPK progress positions, recognized MD SRAM bases and unsigned-wrap examples checked. Source-level review only: no local AVR build or hardware. 2M throughput, fast CRC and bus timing require separate hardware validation. No enabled module or compiler changes, no master changes or physical writes.

Excluded draft: `experiment/size-r126-gbm-fixed-hex-buffer` at `d3d3a288a76a9626655dfbd30ee3e21e7ed15bae` was created during exploration but excluded because its callers are ENABLE_FLASH-only; it is not in the request and will not be measured or integrated. The active MD diagnostic-label candidate replaces it. Some selected multi-core helper candidates also touch optional flash paths while preserving guards and have active call sites.

Acceptance: `bounded_flash_for_double_ram`, `auto_integrate=true`, `dry_run=false`. Target three-digit cumulative Flash reduction (300 B or more if feasible), not measured or guaranteed.

| Candidate | Full SHA | Stable patch ID |
| --- | --- | --- |
| r126-md-sram-geometry-conflict-resolved | `5f2fe435a4a0b135f8f3b57a7cdf6208302aca7e` | `8507d46d16d185ecac091dab4549eb1cee6ef469` |
| r126-crc32-shared-whole-byte-step | `1092e32f1daf07d137dc1b84a64faa12227bdd07` | `1e764d83358f09e10ecef9bb0b93b16776b973fc` |
| r126-sv-sram-read-verify-traversal | `50b95d30da571ac850e08fbd5beca1cde52e7b0f` | `73c07eeb1369fac687d337dfa42e070f7b32e96d` |
| r126-n64-mpk-header-offset-table | `9837b44a10ae6c29de1ce39a391b1bb38f4233db` | `9850dfed05bfa29f41af412facb84ebfdc74e4da` |
| r126-n64-mpk-progress-from-address | `01b36b5080503dbf3f641c4c16035e3555260a42` | `0583ee11aae4dcb54f97d712daffff43f7bc9df2` |
| r126-gb-existing-forbidden-char-set | `2a2a612c7f345ed5cba5898696c3c21b3f5e3e05` | `1b53c057003bd2d3bfdb6447ad4bcc04944afca4` |
| r126-msx-dos2-fmpac-shared-read | `d2e8ac67862b4cfc424dea46f8c75e843af722f8` | `fb55a74a616de2d6c0ffa8d9dd66d5dd6b41b73f` |
| r126-core-reuse-skip-line-fallback | `35a4e761916f26832f6f16573e690b65fc4e426e` | `272069c30ca6cceb2d62d72b261faaf8620d94e7` |
| r126-pc-file-write-position-update | `f1257c20f966a793515bc7b97265d8b66c6dd26d` | `c6ade0f959d14480fa9bf8f0cffc1bcfbd5f3815` |
| r126-existing-header-keys-to-progmem | `5b6e0173734d0564ce22b1b5fcccd4a871de18bd` | `b0547fb9abd554d29e5af699509e5802f37d099c` |
| r126-snes-sfm-checksum-keys-progmem | `8db6289d80dbeeaff279684565ebab98dfc2679e` | `dc3103a57261522198985b2d53a04016175751a9` |
| r126-md-sram-error-labels-progmem | `22d08aed184140b196062932bdae0b038e08a740` | `8aadf5d9fab80c0756468da23a71c26aef8db6bf` |
| r126-existing-root-browser-reset | `dd11fe6e5f6820dcc9b27d2685b63a830b101728` | `a40adb386a2b363e868f71993411964136d85f54` |
| r126-existing-prompt-wait-pairs | `14b8ddd56b030035cadf33becd087215d033b8fb` | `86045c7c10c82dcd70520677cf0d9b7b692faf7d` |
| r126-existing-rom-name-lines | `fec68ef1ba379c2f45746c0204f9ef5f7358b39c` | `e690f0384396780783a0aa0698a073267e8adcae` |
| r126-existing-filename-update-pairs | `6feb7ec843b4a825c44eaa3c70df4840c40acdc5` | `a1d9044e2ede169c532a58e07095587dad4d9a50` |

## Review rationale

### r126-md-sram-geometry-conflict-resolved
MD.ino: SRAM geometry pending conflict

Resolve round125 pending_conflict against the adopted shared header reads, preserving reads and all branch/error gates. Rework span expression and explicit recognized-type guard. Checked recognized bases with unsigned wrap boundaries. Original single -12 B, cumulative remeasurement required.

### r126-crc32-shared-whole-byte-step
Cart_Reader.ino and N64.ino: CRC32 full byte update

Share complete byte CRC32 update instead of only contribution; same two lookups and polynomial, no extra table reads, seeds, alternating NES reads, N64 GPIO/NOP and byte order unchanged. Checked 1,024 representative state/index pairs and XOR identity for all upper state bits. R125 consolidated contribution only. 2M and fast CRC throughput untested.

### r126-sv-sram-read-verify-traversal
SV.ino: SRAM read/verify traversal

Share SRAM read and verify bank/block traversals, preserving initial dummy read, per-byte bank/address order, file read/write boundaries, writeErrors count and control setup. R88 only narrowed counters; no timing changes inside bus primitive. Hardware timing pending.

### r126-n64-mpk-header-offset-table
N64.ino: four Controller Pak header offsets

Replace four identical checkHeader calls with four flash-resident offsets in original order, same reads, failure count, messages and TOC logic. Previous MPK trials addressed progress or close, not header offsets.

### r126-n64-mpk-progress-from-address
N64.ino: Controller Pak progress counters

Derive progress from existing 512-aligned loop address at four MPK paths, preserving each 0x7FFF total, initial zero, 512..32768 updates, and blink/delay/file/interrupt ordering. Checked all 64 positions. R100 shared a helper but kept separate counters; this removes counters.

### r126-gb-existing-forbidden-char-set
GB.ino: header title character predicate

Reuse linked flash forbiddenFileNameChars only for GB's nine-character predicate, preserving isprint, underscore collapsing, untrimmed cart-ID detection and later trimming. Exhaustive 256 byte predicate check. R116 addressed common ROM-name builder and DB save names, not this GB-specific path.

### r126-msx-dos2-fmpac-shared-read
MSX.ino: DOS2 and FM-PAC ROM paths

Combine two already outlined 64K mapper paths, select original register 0x7FFE or 0x7FF7 and toggle MERQ only for DOS2. CS1 enable/read/disable order and bank writes retained. R89 outlined common bank loop; this targets residual callers. Timing untested.

### r126-core-reuse-skip-line-fallback
Cart_Reader.ino: DB line scanning

Reuse skip_line for get_line fallback scan. Remove unused signed counter and compare int read value directly; FsFile byte reads are -1 or 0..255, identical CR/LF consumption and EOF. Preserve LED, bounded first read, terminator and seek behavior. Prior noinline trials were on other functions.

### r126-pc-file-write-position-update
PcStorage.cpp/h: cached and paired write position

Share unsigned position advance and maximum size update in normal cached and paired stream writes. Same done/used/pos order, byte counts, 32-bit wrap, dirty/flush/checkpoint order; no object fields added. Prior PC payload work targeted wire serialization. Extra call per chunk needs hardware throughput check.

### r126-existing-header-keys-to-progmem
MD/SNES/GBA/SV: six comparison keys

Move six equality or fixed-prefix comparison keys to flash using linked strcmp_P/strncmp_P. Preserve text, comparison length, gates, errors and hardware operations. MD settings and lock-on key, SNES 3BB0/STARFOX2, GBA PEAJ, SV 8B86. Distinct from earlier MD prefix keys; no bitwise strcmp-result tests changed.

### r126-snes-sfm-checksum-keys-progmem
SNES/SFM: common checksum keys

Pool zero checksum key in program memory, move FFFF to PSTR and replace equality checks with strcmp_P at both final validity gates. Preserve exact termination and filter order. R111 tested numeric gates, R125 shared RAM-string predicate; this changes key storage only.

### r126-md-sram-error-labels-progmem
MD.ino: unsupported SRAM diagnostics

Move three unsupported SRAM diagnostic labels to flash with existing F() print overload. Exact bytes, numeric renderers, line breaks, fatal path and GPIO order unchanged. Prior MD SRAM candidates changed geometry/reads, not these strings.

### r126-existing-root-browser-reset
PCE/SFM/SV/GBM: eight browser root pairs

Reuse linked resetFileBrowserToRoot at eight reset/root pairs. Keep browser captions, display, file opens, errors and hardware guards. R124 combined screen clear/root, not filePath reset/root.

### r126-existing-prompt-wait-pairs
MSX/PCE/SFM/GBM: eleven prompt/wait pairs

Reuse linked promptAndWaitForButton at eleven exact prompt/update/wait pairs. Keep earlier blank lines, captions and subsequent resets/operations. R119 targeted NGP/WS/VB; R121 GBM attempted a different helper; R124 targeted blankLine plus existing prompt helper. Flash-only guards remain.

### r126-existing-rom-name-lines
SFM/VBOY/NGP: three ROM-name lines

Reuse linked showRomNameLine at three exact label/value pairs, preserving other fields, termination, refresh and logging. Earlier NGP report changes addressed file output, not these UI pairs.

### r126-existing-filename-update-pairs
PCE/SFM/GBM: four filename/update pairs

Reuse linked showFileNameAndUpdate for four exact pairs; retain prior folder/NP labels, slash, EEPROM increment and file closes. R123 path progress targeted filePath, not filename. Optional flash guards remain.

