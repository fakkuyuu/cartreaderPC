# Round 127 - size candidate submission

Baseline: `2778fbc9c102a31be84fe4c1c95a6d7a5ac30079` (hw3-flash-off), Flash **189822 B**, static RAM **5018 B**.

Previous integration: https://github.com/fakkuyuu/cartreaderPC/actions/runs/46889192942 (14/16 adopted, Flash -316 B, RAM -80 B; no pending conflicts). The original work stopped after 12 commits; the remaining four were created from the same finalized base. All 16 refs, full commit SHAs, direct single-parent ancestry and source-only diffs verified. No active measurement run before submission.

Ledger: 1151 historical entries, 1 missing patch ID, no candidate ID or known historical stable patch-ID matches; 16 distinct stable patch IDs in this batch. API-based stable patch-ID reconstruction verified against one single-file and one multi-file known R126 patch. Authoritative git-based precheck runs in Actions. Source review and 271616 formula/predicate cases passed; these checks are not firmware execution. No local AVR build, hardware test or throughput benchmark. New helper calls in bus/CRC-related paths need hardware timing validation; preserve bus transaction order and explicit NOPs. No Config.h, compiler flags, master or hardware writes changed. Size estimates are not measurements. Acceptance: bounded_flash_for_double_ram; auto_integrate=true; dry_run=false.

| Candidate | Full SHA | Stable patch ID |
| --- | --- | --- |
| r127-nes-mmc3-outer-register-pair | `2b0ab7f662bbae9095e2d7b3b6e3e5fa40fc38e5` | `4bfc19fdc753dec1502dec5cb1fc46d4a34f836e` |
| r127-nes-mapper37-boundary | `a42464c11f5569ed98d83fc48cb8d8c20b0407c1` | `4bfd62dbb642e479bc6443a1718b26861f72026e` |
| r127-snes-special-chip-capacity | `cdf195475b0026f01b9f098c866eb436bb781ebd` | `d9adb769d75fb8fe5ebf01cc9fe17350f92ecf69` |
| r127-snes-checksum-fixed-loop-width | `941c2a5a1ac87a1c3ecdcf3ccc7aff5537184ea5` | `acb9f1da775db91e14bbc4897d163e4372397ab9` |
| r127-snes-sfm-ascii-code-predicate | `5084eb12bbb43ce1db2fb6a6589b8432a4b77c1c` | `b414cea55e7728f591ce9d414699cd693025df6e` |
| r127-snes-db-special-size-membership | `6e0bed9959715b35e1ca77c480752901c2003946` | `64c66676b51809d537bd0a8438e69b45ecad8e20` |
| r127-pc-root-path-checks | `3b54b1b884ea2080bb4636cd6772a4f957a0d3a5` | `8e9ab50737b201ed5fdb2619bc244210cda512e8` |
| r127-gb-cgb-header-flag | `7cccd28f52f20e719afe5f36327b7bba7d5b47bc` | `a071b6c94a1e3220224fb85f761c1b1f24e92c31` |
| r127-msx-existing-filename-predicate | `8d25fae07a01197c03def0fe3946f5df3e872be7` | `b4732d07af33ef29239fc892ac507d83dab1cc25` |
| r127-ngp-progress-from-block-address | `5a9a08b422e1e452ce3eb3185bbeffb1d7ba73fe` | `1036ec83d17abdfcb58f7f075efdd5d30c6dad18` |
| r127-n64-special-slot-command | `8ac0e994bc98d3fcb474dc2d9bd3242d79f70893` | `9807ccc49d666b29b731bd6cbdcabff46fc44e34` |
| r127-gba-snes-db-fixed-field-reuse | `55a3004c6a200d2f7e7a9a4b74f6ca462849dc15` | `4bc7fbf96e5a5d761de9344a88c3852310bb8f84` |
| r127-sfm-existing-ok-update | `4dc20c34abb9cd2d31a3af62fa31d75837f87b87` | `335b7e969cdfa80c88b643c461ad4f96022a7d53` |
| r127-sfm-sv-existing-status-helpers | `f6d4f9936076d706eea999418fdc7cecd1de93eb` | `af59a0f7933f02f2ec49e91a4d4cd4427a47e191` |
| r127-core-pc-extension-keys-progmem | `e2d4e164d010da9b1833ddb822685e12d0f2ea70` | `c18ac86974e1f1ffe06ffb445c4cb0f170785565` |
| r127-existing-save-path-prompt-helpers | `c4c5cd93d97bd7f313b4d8007df6424f3927c7e2` | `407abc839879c74cc27b69eae67ce45cb7d48296` |

## Review rationale

### r127-nes-mmc3-outer-register-pair
NES: MMC3 outer register pair

Share the already-specialized 0x5000 then 0x6000 writes for PRG mapper 997 and two CHR cases; merge the PRG upper-half flag into the argument. R68 used generic write_prg_byte and separate branches (+70 B), R100 computed only the PRG value (0 B); current linked register helpers and combined call are different. All 16-bit i values with both half flags checked; register order and other writes unchanged.

### r127-nes-mapper37-boundary
NES: mapper 37 PRG/CHR outer boundaries

Share only mapper 37 boundary writes 0,3,4 at bank 0,stride,2*stride; retain distinct PRG stride 8 and CHR stride 64 and mapper snapshot. Checked all 65536 bank values for each stride. R97 attempted all MMC3 family logic; this is a narrower helper.

### r127-snes-special-chip-capacity
SNES: special chip capacities

Combine 67/69, CX4 2/3, and HiROM 245/249 capacity assignments using the original 2x or 4x ratios. Preserve invalid CX4 behavior, chip priority, ordinary header fallback, and header read order. All 256 chips, both HI predicates, 16 CX4 nibble values checked. R119 shared normal bank-count formula, not special overrides.

### r127-snes-checksum-fixed-loop-width
SNES: checksum fixed-length counters

Narrow only the fixed 768/8192/2048/4096-block loop counters to uint16_t; assign cumulative sum after positive fixed loops. Preserve block read count/order, modulo 65536 sum, mirror arithmetic, and dynamic filesize queries. R85 extracted a shared outer helper (+44 B); this does not add calls.

### r127-snes-sfm-ascii-code-predicate
SNES/SFM: three ASCII code predicates

Share the exact digit and A..z byte predicate, with unsigned range folding, at the SNES fallback and SFM title/code reads. All 256 bytes checked; no new character acceptance, preserve SFM read order, length caps and termination behavior. R114 addressed only SNES fallback cursor, R125 prefix bytes.

### r127-snes-db-special-size-membership
SNES: alternate configuration size whitelist

Replace six equality tests by flash byte membership with explicit nonzero guard. All 256 byte values checked; only 10,12,20,24,40,48 accepted, preserve checksum gates, short-circuit, DB I/O and display. Earlier DB candidates changed fixed fields/labels, not this whitelist.

### r127-pc-root-path-checks
PC storage: physical root-path predicates

Remove redundant root string compare in physicalPath (absolute-path branch handles slash with identical two-byte capacity requirement); use exact slash-and-NUL test in chdir. Preserve null/empty handling, relative/absolute path bytes, capacity gates, remote routing and error paths. R110/R117 shared slash-prefix formatting; this does not.

### r127-gb-cgb-header-flag
GB: CGB title length flag

Recognize exactly 0x80/0xC0 with one masked flag and reuse it for title length and serial extraction. All 256 values checked; title loop does not change sdBuffer[0x143]. Preserve existing short-title behavior and sanitization. R125/R126 changed character membership, not the CGB flag.

### r127-msx-existing-filename-predicate
MSX: database title forbidden characters

Reuse linked flash forbiddenFileNameChars with explicit nonzero guard. All 256 byte values checked against nine original characters; keep MSX-specific nonprintable behavior, trailing spaces, output length and PC title log. R116 common builder/R126 GB only; MSX was not changed.

### r127-ngp-progress-from-block-address
NGP: ROM progress value

Remove redundant progress local; addr starts at zero and advances by 512, so addr+512UL is the same modulo-32-bit count at each update. Preserve LED test, byte read/write, file and progress order. R126 MPK address-derived progress was rejected; this is a separate NGP loop with different code generation.

### r127-n64-special-slot-command
N64: multicart slot 0/21 command

Merge the two special slot branches with cmdOne=0 and original cmdTwo=0x0800/0x0c00. All 256 slot values checked. Other slots retain ROM-address reads and all mapper writes in original order. R114 changed multicart title comparison, not command selection.

### r127-gba-snes-db-fixed-field-reuse
GBA/SNES: existing fixed-field byte reader

Move the existing linked SNES fixed-field reader into the shared sketch and reuse at both GBA four-byte field sites; preserve single-byte reads including -1 cast, NUL termination, skips, match tests and menu flow. R119 GBA alone outlined skip+serial (+30 B); this reuses existing SNES body without changing skips.

### r127-sfm-existing-ok-update
SFM: nine OK/update pairs

Reuse the linked showOkAndUpdate at nine exact SFM sites. Preserve preceding flash status tests, following operations, output and update order; optional flash guards unchanged. Existing helper already used in GB/N64/MD.

### r127-sfm-sv-existing-status-helpers
SFM/SV: verified and clock-generator error paths

Reuse two linked status helpers at four exact pairs, preserving success gates, fatal diagnostics, clock guards, waits, and original display/operation order. R119 shared corrupt-header messages, not these paths.

### r127-core-pc-extension-keys-progmem
Core/PC: five case-insensitive extension keys

Move .nes/.gba/.sfc/.smc/.txt comparison keys to flash with AVR strcasecmp_P. Preserve length/null/flag checks, case-insensitive equality, match order, save-title handling and PC/SD database routing. R116 used byte arithmetic (+84 B/-6 B); this retains library comparison semantics, changes storage only. Flash cost of additional library code must be measured.

### r127-existing-save-path-prompt-helpers
MSX/PCE/SV/VBOY: seven existing helper sites

Reuse linked helpers at seven exact sites, including VBOY save close/display sequence, MSX selected path and saving screen, SV saved-to display, and three MSX/PCE blank/prompt pairs. Preserve earlier CRC, file close, directory and display order, suffixes, and waits. R120 covered GB/MD save completion; R124 blank/prompt sites were other cores; R123/R126 changed different path/prompt sequences.

