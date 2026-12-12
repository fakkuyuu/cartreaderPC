# Mode 39 live native double-loss repair

Base: e228b88bddda8df87ed52777fd487ca0bee0dd94 (offline capture).
The AVR firmware, negotiated mode, frame and window sizes, checksums,
existing partition search and serial control packet formats are unchanged.

## Windows build

Use the same architecture as the Python used for the existing PC EXE.
From the repository root, with the tested x64 compiler:

```powershell
gcc -std=c11 -O3 -Wall -Wextra -shared pc/gba_double_repair.c -o pc/gba_double_repair.dll
$env:GBA_NATIVE_TEST_DLL = (Resolve-Path pc/gba_double_repair.dll).Path
python -m unittest discover -s pc -p "test_*.py"
python pc/replay_gba_double_loss.py --library pc/gba_double_repair.dll --self-test
```

The existing PyInstaller EXE build must additionally include the binary
in its extraction root, for example add
`--add-binary "pc/gba_double_repair.dll;."` to the established command
(adjust the source path to its working directory). Preserve all previous
GUI, asset and self-test settings. The native module loads the bundled
DLL from sys._MEIPASS in a frozen EXE; source mode loads the DLL beside
gba_native_repair.py. No PATH search or separately installed DLL is required.
Run the usual EXE --self-test. With native repair disabled or a missing
DLL, the legacy transfer still works.

## Real hardware comparison

Do not rebuild or flash the firmware. Keep mode 39, 512-byte frames,
524288-byte reply windows, baud, serial read settings and RX trace
settings unchanged. In transfer_settings.json set:

```json
{
  "gba_2m_repair_capture": false,
  "gba_2m_native_double_repair": true
}
```

Merge these two keys into existing settings rather than replacing the file.
Both options default to false. Diagnostic capture and live native repair
are mutually exclusive to preserve the capture baseline.

Run the same two normal 8 MiB GBA ROM dumps and a normal SAVE read.
Confirm both full ROM hashes and the save hash against the known good files.
Compare the Validated seconds, retransmitted blocks, end_timeouts,
repair_us, and the new [GBA 2M native double] line.
If the line has active=0, diagnose the DLL packaging/loading or capture
setting before measuring. Use the Validated interval, not Transfer complete.

## Bounded worker design

A single worker is initialized before the old-baud ACK. ctypes.CDLL releases
the GIL for the C search. The receiver never waits for the worker while
receiving payload. Only spans already uniquely partitioned by the existing
logic qualify. A matching four-byte header, exactly 510 payload bytes,
complete CRC trailers, and an empty legacy candidate set are required.
The worker performs the exhaustive two-deletion search from the offline
experiment; the original receiver may accept only a result bound to the
same span key and block index in the same round. The Python wrapper
independently checks both CRCs and the 512-byte length. Ambiguous, invalid,
late or unavailable results leave the original retry path in place.

The queue admits at most 8 unfinished searches, including any previous
round's running call. The receiver's post-round recovery phase budgets
4 ms for waiting/submitting new searches per round, not per frame.
It does not wait for late jobs; cancelled/late jobs cannot enter another
round. Windows thread scheduling can overshoot a requested timeout.
The C library's fixed-size search may finish after cancellation; it
cannot access the wire, the block dictionary or any output file.
On transfer failure or completion, queued jobs are cancelled.

New profile:
- eligible/submitted/staged/completed/recovered: counts of offered,
  scheduled, pre-end scheduled, consumed and accepted proposals.
- overlap_recovered/post_recovered: accepted results classified by
  submission phase (not a claim that all worker time overlaps).
- no_match/ambiguous/errors/busy/late/discarded: fallback diagnostics.
- native_us: total search time of consumed results, excluding discarded
  and unfinished results; wait_us: time actually spent waiting.
- repair_us in the existing profile includes the receiver's recovery
  work, including waits. No sums of overlapping times should be
  interpreted as a guaranteed improvement.

Adoption requires unchanged ROM/SAVE data and actual speed improvement.
The prior Windows replay estimated 0.10-0.33 s per dump depending on
overlap, but the live overhead and receiver contention remain unmeasured.
