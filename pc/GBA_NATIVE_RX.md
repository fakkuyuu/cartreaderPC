# Mode 39 Win32 native RX experiment

Base: 6281cc2c24857fd2dcfe36dbdfc929f5d42e3c3e (native-span repair).
The accepted base measured 43.941 s mean, 186.43 KiB/s, 39 retries.
This experiment changes only the PC payload read primitive and diagnostics.
The AVR firmware, baud rate, window, frame size, CRCs, repair algorithms,
DLL used for double repair, and ACK/final handoff remain unchanged.

## Build and measure

Compile the new independent DLL using the same architecture as the PC Python:

```powershell
gcc -std=c11 -O3 -Wall -Wextra -shared pc/gba_native_rx.c -o pc/gba_native_rx.dll
python -m unittest discover -s pc -p "test_*.py"
```

Use the established PyInstaller command, additionally including
`--add-binary "pc/gba_native_rx.dll;."` (adjust source path to the build
working directory). Keep the existing gba_double_repair.dll bundled.
The native RX loader reads only its absolute bundled/source-local path.
Run the EXE self-test as usual. Do not rebuild or flash the AVR.

Merge these settings into the current transfer_settings.json:

```json
{
  "gba_2m_native_rx": true,
  "gba_2m_native_double_repair": true,
  "gba_2m_repair_capture": false
}
```

Keep the existing mode 39, 512-byte frames, 524288-byte windows, 2 Mbps,
RX trace and all serial settings. Dump the same 8 MiB ROM twice and read
SAVE once. Check the full CRC32/SHA256 against the accepted build.
Use Validated seconds, not Transfer complete seconds.
Report both the native RX and host interval lines.
If the result is close, compare against native RX disabled in the same EXE
with all other settings unchanged. No assumed speedup.

## Design

The Windows pySerial backend normally performs ClearCommError in both
in_waiting and read. The shim combines the queue inspection and overlapped
read in one C invocation and reuses one buffer of capacity 65536.
It reads the current queued byte count (capped at capacity), or one byte
if the queue is empty. It does not wait for a fixed batch to accumulate,
change COMMTIMEOUTS, enlarge the driver buffer, or purge the input.
It borrows the already-open pySerial HANDLE and OVERLAPPED without opening
or closing either. Only the original receiver thread reads, and every
read completes before the next one starts. CRC parsing and recovery
receive the same ordered bytes. The ready handshake and final confirmation
use the original Python read path.

The optional setting defaults false. Missing/incompatible DLL or backend
falls back before negotiation; a read failure after starting native reads
is explicitly reported and fails the transfer rather than silently
switching paths with uncertain stream state. No capture mode combination.

Win32 API references:
https://github.com/pyserial/pyserial/blob/master/serial/serialwin32.py
https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile

## Diagnostics and limitations

Native RX active=1 reports calls, bytes, empty reads/queues, sync and
pending reads, maximum observed queue size, capped reads, and communication
error flags. ce_rxover_reads, ce_overrun_reads, ce_frame_reads,
ce_rxparity_reads and ce_break_reads count read calls that observed a
flag, not bytes lost. Zero flags do not prove there were no USB/driver
losses. The earlier fixed-size batch read and enlarged RX queue experiments
were not adopted; this preserves the original auto-size strategy.

Host interval ready_ack_done_to_finish_us measures from completion of
the host's ready ACK write through the final confirmation read.
receive_round_us sums receive_window time including overlapped repairs;
restore_us measures return to old baud/timeout. These intervals do not
have precisely the same boundaries or clock as AVR stream_us. The
remaining difference is not automatically removable overhead.

Local check: the exact C and Python shim sources were compiled/tested
against a mock Win32 API on Linux: 5 normal cases (including pending,
empty, partial, capped and flags), 5 error cases, exact returned data,
single queue check and counter accounting passed. Git blob hashes match
the tested sources. The real Windows ABI/compiler, CH340 driver,
full PC regression, EXE build, and performance remain unverified.

## Optional post-wait queue drain (ABI 2)

This follow-up is based on c7ddf2a33f89f78a6c09e18569813f932bd0fac5.
Rebuild the native RX DLL and bundle it with the matching Python code; the
old ABI 1 DLL is deliberately rejected before negotiation. No AVR changes.
Preserve any locally applied transfer-timing display fix in both A/B builds.

Keep gba_2m_native_rx true and compare gba_2m_native_rx_drain false
(control) against true (experiment) using the same EXE, 512-byte frame,
524288-byte window, mode 39, repair and serial settings. Drain defaults
false. After a successful one-byte read on an initially empty queue, the
experimental path checks the queue once and reads only the bytes already
reported there, bounded by remaining buffer capacity. It returns immediately
if that queue is empty; it never waits for a fixed batch or changes
COMMTIMEOUTS. As with the control, the read itself uses existing driver
timeouts. Both operations must complete before the shared OVERLAPPED is
reused. Any Win32 failure fails the transfer, with no mid-stream fallback.

The profile separates DLL calls (calls) from Win32 ReadFile attempts
(readfile_calls) and ClearCommError attempts (queue_checks). drain_reads
counts attempted second reads, drain_bytes counts their completed bytes,
and drain_mode identifies the selected path. empty_queue counts the initial
empty-queue decisions, empty_reads counts empty DLL results, and communication
flags count queue observations. process_cpu_us is process-wide user+system
CPU time from native reader creation to profile collection (includes setup,
repair threads and other process work). It is not driver CPU usage.
RX trace chunk sizes now describe chunks returned to Python, not individual
ReadFile operations.

Perform five alternating runs per setting with identical ROM, cable and
system conditions. Record Validated seconds, full CRC32/SHA256, readfile_calls,
calls, queue_checks, process_cpu_us, ended_deficit_bytes, retries, and
timeouts. Confirm SAVE read and auto-dump once. Do not infer lower wire loss
or faster transfer from fewer DLL calls alone.

Local C mock: 15 cases passed (baseline, 1+31 drain, queued input, timeout,
empty drain, capacity, partial reads, pending reads, second-read failures,
invalid counts and capacity). Linux mock only; real Windows DLL, EXE,
full regression and hardware performance still need validation.

## Packet32 / one ReadFile per typical delivery (ABI 3)

Base: dcd0472eae095a3c3fb5d9179b1cf37a5e3b1f91. The drain experiment
(132/134) returned almost entirely 32-byte chunks, used about 267k DLL
calls vs 532k, and reduced process CPU from 9.656 to 7.602 s (medians,
3 control / 2 drain measurements). Validated time was essentially unchanged
at 43.913 s; wire deficits were not reduced. Keep drain as the control.

Keep gba_2m_native_rx and gba_2m_native_rx_drain true. Toggle the new
gba_2m_native_rx_packet32 setting (default false). When true it overrides
drain and issues one overlapped ReadFile of at least 32 bytes (or the
larger already queued amount, capped at buffer capacity). Only during
mode-39 payload, after ready marker and before ready ACK, save the exact
Win32 COMMTIMEOUTS, set read interval/multiplier to zero and total
constant to 1 ms, leaving both write timeouts unchanged. Restore before
the final successful ACK or on any exception/cancellation. Ready and
handoff reads keep the existing settings. No baud/DCB/purge changes.
The previous 512/1024-byte, 6-ms batching experiment is not repeated;
this much smaller request is based on the observed delivery size.
Unlike drain, this can wait briefly for a partial packet, including a
short end marker. The actual wait depends on the Windows driver and timer
granularity, not a guaranteed 1 ms ceiling. Do not assume speedup.

Rebuild ABI 3 DLL and matching EXE, keeping Codex's local transfer timing
fix. No AVR build/flash, Actions, protocol, repair, window, or serial
adapter changes. Compare drain (packet32_mode=0, drain_mode=1) with packet32
(packet32_mode=1, drain_mode=0) in alternating runs. Report Validated time,
DLL calls, ReadFile calls, queue_checks, process_cpu_us, read_sizes_top,
ended/timeout deficits, retries, end_timeouts, CRC32 and SHA256. Successful
packet runs must show packet_timeout_active=0 at completion. Retain drain
if packet32 adds latency, errors or losses without a clear CPU benefit.

Local verification: the exact C source compiled with GCC -std=c11 -O3
-Wall -Wextra -Werror against mock Win32 API (19 cases passed); exact
Python wrapper syntax and six isolated fake-library tests passed.
Added integration tests for timeout setup/restore order and read failure;
full PC regression, Windows DLL/EXE build and hardware not run here.

## Hybrid: packet32 bulk, drain at round tail and retries (ABI 3)

Base: 2e0b7dcb25b62000eed5f215be2ea9e5d55dbdb5. Same-EXE hardware
comparison: Drain 43.918 s / 6.500 CPU s (3 successful runs, one
additional startup UART error); Packet32 44.136 s / 3.824 CPU s (4 runs).
All completed ROMs matched CRC32 and SHA256. The 0.218 s mean penalty
may include short-read timeout waits, but the precise cause is unproven.

Keep the ABI 3 native RX DLL and rebuild the EXE with the matching
Python code and Codex's timing display fix. No C DLL source, firmware,
wire format, CRC, repair, window or handshake changes. Optional setting
gba_2m_native_rx_hybrid defaults false and overrides packet32/drain when
true; keep gba_2m_native_rx enabled. The two older modes remain selectable
when hybrid is false. All mode-39-only checks remain in effect.

Before each ACK that releases a payload round, select Packet32 for round
zero if its expected wire length (522 * requested blocks + 6) is greater
than 8192 B; use Drain for every retry or smaller initial round. During
a packet round, subtract the actual returned byte count and restore the
saved 20 ms timeouts before the first read with at most 4096 expected
bytes remaining, then use Drain for the rest of that round. This threshold
is a heuristic, not a framing boundary: larger losses can leave packet32
active at the tail. The existing parser, CRC checks and retransmission
remain authoritative. Restore before final ACK and on exceptions. All
switches happen with no outstanding read; write timeouts stay unchanged.

Report hybrid_mode, hybrid_packet_rounds, hybrid_drain_rounds,
hybrid_tail_switches, hybrid_packet_calls/bytes, hybrid_drain_calls/bytes,
packet_timeout_active, existing ReadFile/CPU/deficit/retry counts,
Validated time and ROM hashes. Successful hybrid runs must end with
packet_timeout_active=0. Compare at least three runs per mode, preferably
alternating same-EXE Drain/Hybrid/Packet32. If startup or other failure
occurs, report it separately rather than discard it silently. Keep Drain
unless hybrid preserves its speed and substantially reduces CPU time.
The 4096 B guard and setup/restore overhead require real driver tests.

Local check: exact Python native RX wrapper compiled and passed ten
isolated fake-DLL tests (mode selection, tail threshold, retries, next
round, empty reads, failed read/timeout setup/restore, ABI rejection).
Additional repository unit/integration tests added but not executed here;
Windows EXE, complete PC regression and actual hardware remain untested.
