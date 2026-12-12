# Round 124 — size candidate submission

Baseline: `56720cc481d3540208818e7b3cb9a40b215aeedb` (`hw3-flash-off`), Flash **191294 B**, static RAM **5098 B**.

Prior integration: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46864430942 (12/16 adopted, -494 B Flash, no RAM change). No active run before submission. All 16 candidate branches are direct children of the finalized base with one source-only commit each.

Review and precheck: 1,103 historical ledger entries, one historical patch ID missing; 16 distinct stable patch IDs, zero matches with recorded historical IDs and zero reused IDs. API patch-ID calculation cross-checked against known historical multi-file ID; authoritative git-based precheck runs in Actions. All candidate refs and full SHAs verified. Arithmetic checks: CRC32 all 256 indices including ignored bit 7; 15,361 MD bank-boundary positions; final block lengths 1–1024. Source-level review only; no local AVR compiler or hardware. 2M throughput and bus timing still require hardware validation. No enabled module or compiler changes; no master changes or physical writes.

Acceptance: `bounded_flash_for_double_ram`, `auto_integrate=true`, `dry_run=false`. Target at least 300 B cumulative Flash reduction if feasible, not measured or guaranteed.

| Candidate | Full SHA | Stable patch ID |
| --- | --- | --- |
| r124-md-ssf2-boundary-arithmetic | `8ca99dbe39397f0a6431ddbe79768bc74d3821d5` | `253d7020dbef768b4bcda912fe385b4d08de2c23` |
| r124-gb-sram-bank-traversal | `1079ab22d7a46744591fa5b2cedbf6c6cef7e8d6` | `24b558161cd3d81ef9f43c4f164cef93765df59c` |
| r124-md-lockon-sonic2-read-traversal | `970c0a3350b576019de7cec664dec6d711c1605d` | `2cd5a09a26108b13b2447737638b0e6977b02004` |
| r124-gba-sram-read-verify-blocks | `33c8115c59a7f7372043b5d48e79613b49339ac2` | `290ba433529dfe2c634e0b0e4a20c185b44a2a12` |
| r124-pc-frame-header-existing-payload | `cd0ee39796e4f8973a84268674db765d9900eca6` | `c84190ce63c613d8903ac34034eec7a910898489` |
| r124-pc-prefetched-span-loop | `fd52a1eec83ee05ec5d9f82b55a7ea23acfa5f55` | `82ba0ec4f18a00b3818f0f58c7aae904981001f2` |
| r124-pc-stream-prefix-existing-payload | `47ec593e5cc23cd7fcf997bdfefd2799f8a40d4f` | `6ed349ab0248c61afcb4a6370dea81d095f4d8e3` |
| r124-crc32-shared-nibble-contribution | `d9462b82b8fb43d2f9736578e80819bce406f3e4` | `bba59e93e4375ef4623be073fa4c89a53e87d183` |
| r124-gb-snes-existing-checksum-block | `46c316a7726724d8c27f26826e8b4cd360378029` | `75653626e08e7ce77cca9ce6b25994c41ce0ce59` |
| r124-gba-flash-block-bounds | `5fb531bf9279f72eff4329d8ba556fbd5ba1d42b` | `2ff9f1132e653336cd244532c08e8e91a24f0d21` |
| r124-md-three-checksum-result | `1213161807cc256b6775005f0f600250d87df4f8` | `218932ae22f75a3b14bcd44d48fa00ab989c48b6` |
| r124-ws-sram-block-index16 | `4a636ecd14150c80f9309c32fe16ae85b70ba1db` | `9369b39e128ec35ad68d82c1d8e07c3fb94db733` |
| r124-pc-frame-trailer-only | `e82d4969e19b7a9803af238b42ba156c44d033f7` | `19a78fda0b09d854ce0e1b9e977400ff9d716600` |
| r124-existing-blank-prompt-pairs | `6878fda6111600cd7f1c67f9c8713539c4b24ecf` | `bacac0ad5a69b5e3ed9c7f8c3d4250fa5836c25f` |
| r124-existing-clear-root-pairs | `09e86c828db18a6096f7b6cfbc56729b80eaf1e7` | `aebd2dc85f28c829e56d2bf31db222de5dfbff25` |
| r124-vb-existing-append-writing-progress | `de0c7f3f83256c822b2a02cdc516e190fe688d32` | `44d5bd8c0b5d93fc725023d9ddb7e19f21e6d278` |

## Review rationale

### r124-md-ssf2-boundary-arithmetic
MD.ino: eleven SSF2/Asteborg bank switches

Replace eleven exact boundary branches with aligned range arithmetic. 15,361 block positions checked; pair-register arguments and offsets match. Keep write-before-offset order. R60 shared pair writes only.

### r124-gb-sram-bank-traversal
GB.ino: SRAM read/write/verify bank traversal

Share outer bank traversal after original MBC2 fix and size/open guards. Preserve verify's narrower MBC1 condition, mode-specific block calls, enable/disable writes, addresses, errors and closes. R56/57 shared inner blocks.

### r124-md-lockon-sonic2-read-traversal
MD.ino: extra ROM dump traversal

Share outer lock-on and Sonic2 traversal; preserve each base formula, size reevaluation, first lock-on header skip, SVP clock flag, checksum destination, LED and progress. R83 shared inner bus read only.

### r124-gba-sram-read-verify-blocks
GBA.ino: SRAM read and verify

Share normal SRAM read and verify loops with block read/write gates. Preserve writeErrors initialization/increments, byte bus order, file positions, failure and UI paths. Earlier write/verify and FRAM trials used different paths.

### r124-pc-frame-header-existing-payload
PcStorage.cpp: CRPC header writer

Reuse linked writePayloadBytes for six-byte stack header after unchanged CRPC magic. Preserve sequence, length, seed and byte/CRC order. R117 outlined header; R123 created reusable loop. Throughput pending.

### r124-pc-prefetched-span-loop
PcStorage.cpp: prefetch stream spans

Share both prefetched span loops, resetting parity per span, retaining prefetchUsed gate, poll/write/CRC order, zero spans and outer prefetch decision. R123 shared non-prefetched spans. Hardware timing pending.

### r124-pc-stream-prefix-existing-payload
PcStorage.cpp: stream handle and offset

Build identical five-byte handle/little-endian offset prefix with put32 and writePayloadBytes; local buffer, same bytes and CRC before prefetch. R117 changed put32 itself; R123 shared payload spans.

### r124-crc32-shared-nibble-contribution
Cart_Reader.ino: CRC32 contribution

Replace 8+16 tables with one 16-word nibble table and two lookups. All 256 input indices checked against baseline including bit-7 masking. Separate polynomial correction and GPIO/NOP/seed/finalization unchanged. R91 used whole-state nibble updates, not this contribution helper. Throughput untested.

### r124-gb-snes-existing-checksum-block
GB/SNES: common SD checksum block

Generalize existing SNES 512-byte sum helper to GB. Preserve reads, sum modulo 65536, repeated filesize query, checksum subtraction and errors. Remove obsolete static prototype. R85 shared outer SNES loops.

### r124-gba-flash-block-bounds
GBA.ino: save flash bounds

Calculate final block count once for blankcheck and verify, avoiding 32-bit per-byte end checks. Keep full blankcheck read, first mismatch error, verify file reads and address order. Lengths 1..1024 checked. R56 verify-only bound trial differs in combined blankcheck/verify implementation.

### r124-md-three-checksum-result
MD.ino: checksum results

Share equality and result dispatch for main, lock-on, Sonic2, keeping newline flag, captions, checksum values and error display. R120 shared rendering/separator.

### r124-ws-sram-block-index16
WS.ino: SRAM block indexes

Narrow both 0..511 SRAM loop counters to uint16_t; retain wide base address arithmetic and byte order. R123 narrowed EEPROM chunk length, not SRAM counters.

### r124-pc-frame-trailer-only
PcStorage.cpp: CRC16 trailer

Share only low/high CRC16 trailer in four frame paths, retaining per-caller flush, payload and checkpoint order. R118 shared whole payload/trailer; R123 shared non-prefetched loops.

### r124-existing-blank-prompt-pairs
Eight cores: 17 consecutive prompt pairs

Reuse existing blankLineAndWaitForButton at 17 exact consecutive pairs across eight cores; surrounding control flow reviewed. Keep display, prompts, reset order, guards and errors. R121 GBM had distinct intervening wait; GBM untouched.

### r124-existing-clear-root-pairs
NES/GBA/SFM/GBM: ten screen/root pairs

Reuse existing clearAndRootDirectory for ten exact consecutive pairs. Only intervening comments/blank lines removed; file selection, SD/PC root dispatch and screen order unchanged. Distinct from path formatting and browser reset.

### r124-vb-existing-append-writing-progress
VBOY.ino: SRAM write progress

Reuse existing appendPathAndShowWritingProgress for exact four-call sequence; preserve path, label, display and bus order. R123 changed path append and close only.

