# PC-only GBA retry diagnosis

Base and unchanged companion firmware: 69ca4d91be6436e0468255ec64eb13f8822052e5.
Branch: experiment/speed-r128-pc-retry-diagnosis.
Keep the tested 262144-byte window and 512-byte frame setting.
User medians on the same 256 KiB-capable build: 64 KiB 53.780 s,
128 KiB 53.954 s, 256 KiB 53.541 s (153.0 KiB/s).
No firmware changes, no RAM CRC experiment, no size-branch integration.

New GBA-only RX profile emits once after successful transfer:
- data_crc_reject / end_crc_reject: CRC mismatch in plausible candidates.
- header_reject: wrong round, index, or end flag in a magic candidate.
- boundary_magic_reject / boundary_header_reject / boundary_end_crc_reject:
  CRC-valid data frame rejected because the following boundary fails.
- timeout_tail_bytes: bytes left in parser at timeout.
- read_chunks / max_read_bytes: nonempty reads and largest returned chunk,
  not driver queue capacity or exact USB packet size.
- expected_wire_bytes / received_wire_bytes: sum of expected and observed
  data-frame and end-marker bytes, excluding ready and handoff.
- ended_deficit_bytes / timeout_deficit_bytes: per-round positive deficits,
  separated by whether a valid end marker arrived; separate surplus count.
- ended_deficit_rounds / timeout_deficit_rounds: rounds with positive deficit.
- round0_sent / round0_missing / retry_sent / retry_missing: requested
  frame counts and still-unvalidated block counts per initial/retry round.

These are parser events/observations, not disjoint unique error counts.
A dropped byte can cause a CRC failure or boundary rejection in addition
to the deficit. A valid-end deficit is stronger evidence of missing bytes
than a timeout, but does not distinguish firmware, UART, USB bridge,
driver, or host parser. CRC-valid data is still not accepted without the
existing complete next-boundary check. No changed reply masks, baud,
timeouts, settings, or transfer writes. Profiling itself adds small host
processing overhead; do not assume unchanged performance until measured.

Test three dumps with exactly the current firmware and settings; compare
CRC32/SHA256, retransmits and all new counters. Follow-up A/B can test
Windows receive buffer/driver settings if byte losses suggest that path.
Added synthetic tests for CRC failure, CRC collision/boundary failure,
bad/missing end marker, and byte/round accounting. No Actions or hardware
test here. 
