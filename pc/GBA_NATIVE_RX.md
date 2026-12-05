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
