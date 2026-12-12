# Round 128 — independent firmware size trials

Base: `7ff35407df12d2b7700f3ed33578fe9b14a97f48`; Flash 189688 B / static RAM 5018 B. Round 127 adopted 6/16, Flash -134 B, RAM unchanged.

Sixteen source-only candidates, each a direct child of the same base. All complete GitHub patches checked against the historical ledger (1167 entries, 1080 distinct known patch IDs, one missing patch ID) and each other: zero known exact patch duplicates. No configuration, feature flags, workflow logic or master changes.

R110 baud-probe pending work is explicitly linked to its original queue entry. R125 MD SRAM geometry pending entry appears stale: R126 adopted the geometry conflict recovery (-20 B); no duplicate resubmission or manual queue edit.

Source-level review and arithmetic/table equivalence checks only. AVR builds and cumulative size results are delegated to the existing Actions workflow. Hardware and throughput are not verified; in particular MD SD reading, N64 fast CRC, Controller Pak, SNES SRAM, NES mapper timing and 2M/raw handoff or baud transitions need physical validation. Raw table byte savings are not predictions of net firmware savings.

Target: seek at least 300 B cumulative Flash savings without unapproved tradeoffs; not guaranteed. Existing `bounded_flash_for_double_ram` policy remains unchanged.

| Candidate | Commit | Stable patch ID |
|---|---|---|
| r128-nes-mapper-block-packed | `991066a188c0b3004ec990230cd5be72ae5d519b` | `d26b82565b9eab54dfc1a724c1be06c8a20fcc54` |
| r128-md-standalone-single-word-reader | `02e34cde05a9a0cd0da25edc810bef14717f0676` | `ea3343a32ce2df809ef3440e6ffadd1ba64655dd` |
| r128-pc-retry-frame-single-runtime | `aa53a8f710298728aaa7e588323157a03a68c61e` | `b497298780884683c6530efce7d8352688ddf690` |
| r128-pc-n64-fixed-handoff-crc | `03272cf3911503473d6c681991862edd1b265b6f` | `0c31421a8f48efc59ebff768d57cddb65fe94cfd` |
| r128-pc-baud-probe-pending-rework | `90f7592f610af57ab524b31ebb1e22bc515871b2` | `e55a95e7392ffba57c97ad15942894cfa3916777` |
| r128-core-nes-direct-command-digits | `a0e20f3c710ff4365767f3f56ef2bb17bb4d2d95` | `a910434ad8e629b13f43badd8fb575c863320f0f` |
| r128-snes-common-sram-bank-mapping | `ed74014b484f0894da4e4649737e05be080165e6` | `69441af8c2761ebad375e1d074942486274cb47f` |
| r128-nes-mapper45-paired-prg-loop | `072379c6e108c89082284fd27b4efde66a540d23` | `d2f6f59fd838961d8afafa2991eb1e60b27b9a62` |
| r128-n64-pak-crc-direct-byte | `4e0a51958684e20462e0b29afc8bff7c2cdb6160` | `81fd1425dc1fb1eae6a6a68a01c5542f451ff28b` |
| r128-gba-flash-id-label-table | `e8b49a7753ae3a8b81d64848f2e7ad55515720af` | `df9ada26a34f47164e8a7d5901e944d87952ad1d` |
| r128-pc-input-ack-owned-buffer | `dba7d65ea8ce69f766787dfdf1f2168d9065e4bc` | `c9802b09732abe08432e1b9e43f42acaac0c189b` |
| r128-core-shared-power-two-fast-path | `d5fc3291cf5681ec1dd4bcee302c887a22f046a6` | `5a24ba4d758cdf61fcfe123f2336cd98b9eee1eb` |
| r128-n64-fast-rom-paired-blocks | `9117d69d17265cfe20d3cf41d4e5ac75dcadc27f` | `20a587f77b3b222baf17d425a1f002576babe888` |
| r128-md-sram-write-lane-fold | `7a3953ca8cb28888ac8a298bc84c6f8fde6729ac` | `2562ab3cd7610da936ba0757307a0860918c5228` |
| r128-pc-baud-transition-helper | `137a3b22d7a197abc58e5ea1f333a2e6935beeb2` | `3b6118839b40fdb00ac2b80c2d1d0103e5e44a41` |
| r128-crc32-eight-nibble-table | `6d8022e9b2e156a0f9330f4e5bcf3dce8cec39f7` | `78ec4f1d670bface98fd45c0f31ebdb55b3ee20a` |

## Review notes

### r128-nes-mapper-block-packed
NES: compressed mapper ID and bounds table. Pack each of 196 rows into two bytes and recover upper ID bits from 32 block endpoints; encode nonzero RAM bounds in 22 sparse row indices. Raw tables 588 to 446 bytes before decoder cost. Checked all 196 rows and all 65536 input IDs; preserve ordering, unsupported-ID behavior and menu enumeration. Distinct from R105/R106 three-byte row packing and R107 bounds dictionary. Maintain block endpoints and exception indices when adding rows.

### r128-md-standalone-single-word-reader
MD: standalone SD reader template duplication. Replace duplicated always-inline checksum/no-checksum readers with one out-of-line word reader, discarding the checksum for the first 256 header words. Preserve bus reads, byte order, NOPs, SD writes and checksum exclusion; additional arithmetic and call timing require hardware throughput validation. Distinct from R83 legacy read-block helpers.

### r128-pc-retry-frame-single-runtime
PC: one raw retry frame sender. Replace 256/512/1024-byte template instantiations and function pointer dispatch with a single runtime frame shift. Validated shift range remains 8..10; preserve offsets, word counts, raw marker/header/CRC bytes, retries, terminators and profiling. Distinct from earlier CRPC framed transport changes. 2M hardware timing pending.

### r128-pc-n64-fixed-handoff-crc
PC: fixed N64 raw handoff packet CRC. Precompute fixed N64D and N64A packets including their original little-endian CRC16, use flash arrays and exact six-byte comparison. Preserve raw bytes, flush, timeout and failure stop. No dynamic payload CRC changes; hardware handshake pending.

### r128-pc-baud-probe-pending-rework
PC: recover pending baud probe loop. Rework R110/R112 pending conflict against current startBenchmarkRate handshake, sharing only dumpPathTest rounds. Byte loop counter safely covers 16/128 rounds. Preserve thresholds, immediate failed-round termination, fallback delays and logging. Explicit resubmission lineage.

### r128-core-nes-direct-command-digits
Core/NES: direct menu digit acquisition. Share digit acquisition for existing two/eight hex and three decimal commands; retain per-character 3000 ms wait, delay, missing-byte zero and NUL termination. Decimal and hex conversions remain separate. R112 shared only hex commands.

### r128-snes-common-sram-bank-mapping
SNES: common ordinary SRAM bank mapping. Share CS-high and size arithmetic for ordinary HiROM, ExHiROM and read-only SA1 branches. Preserve bank/start/capacity, SPC7110 special register setup/restore, LoROM and SA1 write behavior. GPIO and SRAM hardware validation pending.

### r128-nes-mapper45-paired-prg-loop
NES: mapper 45 paired PRG loop. Use a two-half loop for paired 8 KiB banks; retain per-512-byte outer and inner register writes, masks, bank 6/7, addresses and final fixed-bank path. R67 shared register primitive; this folds paired loop bodies. Timing pending.

### r128-n64-pak-crc-direct-byte
N64: direct-byte Controller Pak CRC8. XOR each input byte into CRC state before eight MSB-first polynomial 0x85 steps. Algebraically accounts for original appended zero byte. Verified all 65536 state-byte pairs using A(old(r,b)) == A(A(r)^b). Preserve 32-byte data CRC; no bus pulse or interrupt changes.

### r128-gba-flash-id-label-table
GBA: save flash manufacturer label table. Replace six chip-ID display branches with PROGMEM table split into original 512K and 1M groups. Same strings, unknown fallback, print/wait behavior and all erase/program/verify decisions.

### r128-pc-input-ack-owned-buffer
PC: direct acknowledgement of private input buffer. Avoid copying already-owned input bytes back into shared request scratch buffer for notification 19. Use existing synchronous notifyPayload; same payload, length, sequence, CRC and flush. Shared scratch is not consumed afterward by this call.

### r128-core-shared-power-two-fast-path
Core: shared integer base-two power path. Retain shared generic exponentiation for other bases/negative exponents; use bounded unsigned shift for nonnegative base-two exponents. All 32768 nonnegative AVR int exponents checked against 16-bit modulo result. R87 inlined shifts at call sites and increased size; this retains shared function. Signed-overflow cases use existing AVR wrap behavior.

### r128-n64-fast-rom-paired-blocks
N64: paired fast-ROM 512-byte transfers. Fold duplicate 512-byte block read/write sequences into two iterations. Preserve addresses, safety NOP, profiler start/end, CRC state, SD write order, LED and progress. Hardware fast CRC throughput pending.

### r128-md-sram-write-lane-fold
MD: SRAM write byte-lane assembly. Fold three byte-lane branches into ordered high/low reads and optional padding skips, preserving file read count/order, byte truncation including EOF, word values and writes. Checked 216 representative combinations. R57 consolidated separate outer write loops; this changes their already-shared inner lane assembly.

### r128-pc-baud-transition-helper
PC: shared serial baud transition. Share three exact flush/delay/end/begin/delay sequences with original 80/80 and 200/100 ms waits. Preserve acknowledgement checks and baud state assignment, fallback and failure paths. Distinct from benchmark probe loop candidate; hardware negotiation pending.

### r128-crc32-eight-nibble-table
Core: halve the CRC32 nibble table. Store lower eight nibble words and restore upper-half XOR contributions after two lookups. Polynomial low nibble is zero, so first correction does not affect second lookup index. Checked 1024 state/index combinations and algebraic identity. Table saves 32 bytes before code costs; no extra lookups, but conditional arithmetic may affect throughput. R126 shared whole-byte update; this halves its table.

