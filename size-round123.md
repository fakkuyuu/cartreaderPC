# Round 123 — size candidate submission

Baseline: `4a883d730dffb1e9f29de0a7287135dbbeac301b` (`hw3-flash-off`), Flash **191788 B**, static RAM **5098 B**.

Prior integration: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46839146647. No active run or existing round123 request before submission. The current analysis brief was reviewed. The 16 branches are separate, single direct-child source-only commits from the final base.

Precheck: 1,087 ledger entries read; all 16 published commit patches checked against historical stable patch IDs, with zero exact duplicates (the API patch-ID implementation was cross-checked against historical single-file and multi-file ledger IDs). The official workflow repeats the authoritative git-based precheck. Candidate IDs and full heads were confirmed against live refs. Source review only; host arithmetic checks include 16,777,216 CRC16 pairs, 256 exponent values, and all three four-bank mapper geometries. No AVR toolchain or physical hardware available in the current environment; throughput, bus timing, and full regression tests remain pending. Existing undefined signed-overflow/overlapping-sprintf behavior is explicitly noted where relevant. Neither compiler settings nor enabled modules were changed. Flash reductions are not measured yet.

Acceptance policy: `bounded_flash_for_double_ram`, `auto_integrate=true`, `dry_run=false`. Target: cumulative Flash reduction of at least 300 B if feasible, not a guarantee.

| Candidate | Full SHA | Stable patch ID |
| --- | --- | --- |
| r123-pc-crc16-algebraic-byte | `a646f5f735f6403cd9a54600f4ecc1cf0b912215` | `a773de15905dcfefd8c5e926ade9d7f5783293a5` |
| r123-pc-unprefetched-payload | `d1b8bd94e244d065750e220d7be499c44d666750` | `b984488cb6d85ab4d91830b7a60ac071e1594b27` |
| r123-pc-validated-reply-prefix | `0f592a352edc47ff2d6c8b722811c4fc40c68dbf` | `800152ddf89ea32a6e147aad013414f16bac3403` |
| r123-pc-retry-mask-existing-decoder | `b1f9e05d4d7928879bcd79cef96d9c2d35a1b25d` | `27209f085e2289a80d642c637d1354660dba5d00` |
| r123-snes-bank-constant-divisors | `65db450fbe230ea6c748eeac5d634cd7e6e08e5b` | `429325e5e209434655c8831894777e6d0a8331ce` |
| r123-snes-sfm-header-power16 | `c299d94a4f2c63f406f07f710710224f35ea16ac` | `0019cd9ca1718462f11692d3c29fbcea0cb4c98d` |
| r123-msx-four-bank-geometry | `d01194c561692649b67dcc87034ac290b96f5979` | `591c12b73a4482f6992f42a68fcf0cb8d63f1ff7` |
| r123-msx-harry-fox-two-bank-loop | `6e0d852a13432945753a674f834659e7b7318324` | `b0d8b4656d09b7b6f7ef3ee87130ca5c885c6978` |
| r123-pce-first-read-segment | `9c1288fa440923220755e3361717fe6b53e886a0` | `4488f31f57431d4ea8497199ea8ced1ad16f9ece` |
| r123-ws-eeprom-chunk-width | `a465e180ae8f302680e52ca3f79189be2b0d4cc4` | `94eecef9dcbcdfb2647dd11fc8dc1896433cfe5d` |
| r123-gb-bounded-rom-bank-shift | `ca6b0bca73f84df49d2e97eb44db2a6ec536d69c` | `1715b84dbe343d4677a6be577392edbb3fd0bd50` |
| r123-existing-selected-path-append | `888a456b1d2bc79e21ff1c84ce1db0ca26bccfd6` | `eea7ef283df210ccca41a562447250cbb35f57c8` |
| r123-gba-snes-filepath-copy | `a170ba17178dcdb02fc89abf0bddda09593614d8` | `8404ba84f702986ee86378d0cef89881d8aafb7d` |
| r123-ws-existing-path-progress | `40b42b20a4370215ce41c8710edbb0e4bdde3e35` | `c4fdb246b37109462c5f5d094a69feb26fcf5bcd` |
| r123-ws-vb-existing-close-done | `e585cc48c4afbe4ad307f7f3dd766fe0676606e6` | `47d631aa1d80f66bd66b70729021cccbec07a13a` |
| r123-msx-existing-saving-folder | `2eeedfbc9b671d700185a955e443f5b78a1c51a7` | `83c48df047b69ddc159d59484d5bef71d42f0500` |

## Review rationale

### r123-pc-crc16-algebraic-byte
PcStorage.cpp: CRC16 byte step

Replace two 16-word CRC16 tables with an algebraic CCITT-FALSE step, retaining noinline. Exhaustive comparison of all 16,777,216 state/byte combinations against actual baseline tables passed. R122 factored tables; this removes them entirely. Preserve wire bytes, seed, I/O order and CRC. Hardware 2M throughput remains untested.

### r123-pc-unprefetched-payload
PcStorage.cpp: ordinary and unprefetched stream payload

Share ordinary frame and non-prefetched stream span payload loops. Preserve chained CRC, empty spans, prefetch branches, raw retries and trailer. R118 shared entire payload/trailer, not the two-span stream loop. Hardware throughput remains untested.

### r123-pc-validated-reply-prefix
PcStorage.cpp: four reply-header predicates

Share four response-prefix predicates only. Keep deadlines, receive loops, CRC, length checks and failure branches unchanged. R113 shared receive loops and outputs instead.

### r123-pc-retry-mask-existing-decoder
PcStorage.cpp: raw retry acknowledgement

Reuse existing little-endian get32 for eight-byte replies; six-byte reply mask reads original two bytes only. Reply size, CRC, timeout, retry handling unchanged. R117 changed decoder implementation itself.

### r123-snes-bank-constant-divisors
SNES.ino: normal header bank count

Both callers set LO=0/HI=1; EX/SA take another path. Keep the original signed-long numerator and divide by the same positive constant for each type. R119 shared the formula. Original signed overflow for malformed oversized headers is outside defined C++ arithmetic; hardware/error-path testing remains pending.

### r123-snes-sfm-header-power16
Cart_Reader.ino, SNES.ino, SFM.ino: ROM exponent decoding

Share bounded word ROM exponent decoder. All 256 byte exponents match repeated doubling modulo 65536. No header reads, chip exceptions or SRAM size logic change. R119 covered bank and SRAM formulas.

### r123-msx-four-bank-geometry
MSX.ino: ASCII8/Koei/SCC ROM dump

Combine existing four-bank loops with selected register base and stride. All three mapper address sequences checked. Preserve each write value, read window and GPIO operation order. Earlier ASCII/SCC trials created separate loops.

### r123-msx-harry-fox-two-bank-loop
MSX.ino: Harry Fox ROM bank sequence

Two identical CS1/CS2 bank pairs become one two-iteration loop. Preserve enable, register writes, read ranges, disable order and NOPs. Previous ASCII/SCC trials covered different mappers; physical bus timing is not tested.

### r123-pce-first-read-segment
PCE.ino: normal, 384 KiB and 2560 KiB dump dispatch

Select first range once and share first-range read across branches. Preserve special bank writes, read addresses, progress, CRC state and file close. R103 cached ROM byte length only.

### r123-ws-eeprom-chunk-width
WS.ino: EEPROM geometry

EEPROM chunk min(total,512) fits uint16_t; keep 32-bit total and iteration offsets, exact reads/writes, addressing, blink, and timing operations. Earlier geometry sharing did not narrow the capped result.

### r123-gb-bounded-rom-bank-shift
GB.ino: header ROM bank count

Only guarded 1..8 ROM header exponent uses the 16-bit shift. Identical 4..512 banks and default; optional flash paths unchanged. R87 attempted every GB/NES shift together (+618 B).

### r123-existing-selected-path-append
SFM/MSX/PCE/VBOY/GBM: seven selected path appends

Reuse already linked appendSelectedFilePath at seven exact sprintf call sites, retaining same global buffers, format and call order. Existing overlapping sprintf behavior is not newly introduced; optional flash guards remain. R120 shared subsequent UI sequence instead.

### r123-gba-snes-filepath-copy
GBA.ino and SNES.ino: direct filePath copies

Use strcpy for complete NUL-terminated fileName to distinct filePath, capacity 100 to 132. Preserve filename and open/error order; no format needed. Earlier name formatter trials did not address these copies.

### r123-ws-existing-path-progress
WS.ino: duplicate path progress helper

Delete duplicate WS helper and call existing linked showPathEllipsisAndUpdate twice; same path, ellipsis, update. Unlike rejected R121 WS println/update, no new helper or arguments.

### r123-ws-vb-existing-close-done
WS.ino and VBOY.ino: save close/done

Reuse linked closeAndShowDone at two identical three-operation sites from next-round report. Preserve close notification and VB dataIn after update. No new helper or changed UI.

### r123-msx-existing-saving-folder
MSX.ino: SRAM output folder display

Reuse linked showSavingFolderLine; keep display clear/update, file open, increment and SRAM logic. R117 changed name formatter, not this exact helper.

