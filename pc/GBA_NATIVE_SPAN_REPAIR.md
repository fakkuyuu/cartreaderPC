# Mode 39 native multi-frame partition repair

Base: 04fbacf1a96448c990c6d3a1b410dd8bc0edbc4d (accepted native double repair).
Only PC Python changes. No firmware, C solver, DLL ABI, wire format, settings,
existing CRC checks, or single-frame repair algorithm changes.

## Rationale

The earlier 111th capture contained 218 retry requests. Comparing captured
spans against final validated references offline showed 148 two-payload-byte
deletions, 34 single checksum-byte deletions, and 36 other losses
(greedy deletion alignment; repeated bytes can admit equivalent positions).
The existing replay could not partition spans containing 50 retry requests.

The new bounded partition search recovered 37 distinct previously
unpartitioned blocks in 16 spans of that capture. All matched reference data.
It tested 18 eligible spans, made 25 native searches, and took roughly
35-41 ms total on the Linux analysis machine. All 37 blocks were in spans
eligible for receive-time staging. Raw retransmission savings for those
37 blocks would be 96.57 ms at 2 Mbps. These are offline estimates on
one capture, not measured live improvements.

The offline analysis ran the exact new solver/worker source (verified Git
blob hashes), the existing compiled native solver, and a local reproduction
of the unchanged legacy partition/candidate functions. It also checked
wrong span keys, mismatching previously accepted blocks, expired deadlines,
and stale rounds. Full PC regression tests and Windows EXE generation
remain required. No ROM-bearing files are included in this branch.

## Safety and bounds

The new search is used only when legacy structural partition and legacy
CRC-assisted partition search fail. It considers 2-4 frames with at most
two missing bytes per frame. The legacy candidate function is reused.
For intact headers with two lost payload bytes, it also invokes the
existing exhaustive native solver, even when a legacy hypothesis matched.
Every accepted frame has both full CRCs matching. The entire received
span must admit a unique validated partition. An ambiguous edge,
multiple valid partitions, native error, exhausted search, or timeout
leaves the original retransmission behavior intact.

At most 24 checked edges and 8 native calls per span; both native task
types share the existing one-worker, 8-pending-task queue and 4 ms
post-round wait deadline. No extra wait budget. The original receiver
owns accepted blocks and only consumes proposals bound to the exact
same span and round. Already accepted blocks may not be overwritten.
Checksum trailer deletion recovery is intentionally not added.

## Build and measure

Use the established PC EXE build procedure from GBA_NATIVE_DOUBLE_REPAIR.md.
The C source/DLL is unchanged, so the existing verified DLL can be reused.
Include it in the PyInstaller extraction root as before.
Run the full PC regression suite with GBA_NATIVE_TEST_DLL pointing to the
existing DLL, including test_gba_span_repair.py, and the usual EXE self-test.

Keep all previous transfer settings:
- gba_2m_native_double_repair: true
- gba_2m_repair_capture: false
- mode 39, 512 B frames, 524288 B windows, 2 Mbps
- same serial/RX trace configuration

Do not flash or rebuild the reader firmware. Dump the same 8 MiB ROM twice
and read SAVE once, comparing CRC32/SHA256 to the known-good values.
Use Validated seconds, not the misleading Transfer complete rate.

The native-double log now includes span_blocks (additional accepted blocks),
span_overlap_blocks, span_recovered (accepted spans), span_native_calls,
span_us, span_wait_us, span_late, span_errors, and other fallback counters.
Existing recovered remains the single-frame native recovery count;
do not double-count span_blocks in the inline aggregate.
Compare against the accepted mean of 44.042 seconds / 72.3 retransmissions.
This is an incremental improvement, not a promise of 187 KiB/s.
