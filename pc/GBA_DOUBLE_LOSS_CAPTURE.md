# Mode 39 separated two-byte loss: offline experiment

Base: 9d7feeef1d5a936b3a833095ddffb6d04bd3798d.
Firmware, wire format and existing repair algorithms are unchanged.

## Capture two real 8 MiB dumps

1. Rebuild the PC EXE using the established build procedure. No firmware rebuild or flash is needed.
2. In the existing transfer settings JSON, add `"gba_2m_repair_capture": true` (preserve every other setting).
3. Run two normal mode 39 ROM dumps with the same 512 B frames and 512 KiB windows. Check the full-ROM CRC32/SHA256 against the known good dump.
4. The new `*.repaircapture.json` files contain the received bytes of spans that still need a retry after the existing repair, the requested indexes and boundary provenance, and final validated payloads for these indexes. They are saved beside the ROM after transfer. **Keep these files local; do not commit or upload ROM fragments.** The capture is capped at 16 MiB of raw/reference data and 16,384 spans. Uncaptured retry requests are explicitly counted.
5. Disable the setting again after the diagnostic. Capture adds work to the receiver; its timing is not an adoption benchmark.

## Build and run the offline native solver (Windows)

Use an x64 C compiler and a 64-bit Python of matching architecture. From the repository root, for example:

```powershell
gcc -std=c11 -O3 -Wall -Wextra -shared pc/gba_double_repair.c -o pc/gba_double_repair.dll
python pc/replay_gba_double_loss.py --library pc/gba_double_repair.dll --self-test
python pc/replay_gba_double_loss.py --library pc/gba_double_repair.dll "C:\path\to\first.repaircapture.json" "C:\path\to\second.repaircapture.json"
```

A matching x64 MSVC developer shell can instead build with
`cl /O2 /LD /std:c11 pc\gba_double_repair.c /link /OUT:pc\gba_double_repair.dll`.
The solver is not loaded or bundled into the PC EXE. No native compiler or DLL is required for ordinary use.
On Linux use `gcc -std=c11 -O3 -shared -fPIC pc/gba_double_repair.c -o pc/gba_double_repair.so`
and use that path for --library.

Run the usual PC regression suite, including `python -m unittest discover -s pc -p "test_*.py"`.

## What to report (JSON summaries only)

- Self-test cases, unique correct cases, ambiguous cases, initialization and median/max native search time.
- Per dump: retry_requests, captured_requests, uncaptured, unconfirmed_boundary, unpartitioned, not_two_payload_deletions, legacy_candidate_present, native_attempted, no_match, ambiguous, unique_wrong_reference, newly_recovered_events, newly_recovered_unique_blocks.
- Native total / potential_overlap / post_round time and wire savings. A single 522-byte retransmission costs 2.61 ms on 2 Mbps 8N1. The estimates subtract post-round or all native time; neither is a measured live speedup.
- Any nonzero unique_wrong_reference blocks live adoption. Capture/replay deliberately excludes spans without trustworthy boundaries or unique legacy structural partition, and never uses the reference to select a candidate. Thus the recovery count is conservative, not a claim that every retry has been classified.

## Exhaustiveness of the native search

Represent the CRC16 state and the internal (uncomplemented) CRC32 state as one 48-bit linear state. Let A advance by one zero byte, and B(b) be the zero-seeded contribution of byte b. Define W(e,b)=A^e B(b). The input s has 510 bytes (m=510); the reference s followed by two zero bytes uses the original seeds. XOR its final state with the original target state to get delta.

An insertion of x at gap i and y at gap j of s, with 0<=i<=j<=m, shifts the received suffix once at each gap. The received-data contributions to delta are

- L(i) = XOR over k>=i of W(m+1-k,s[k]) XOR W(m-k,s[k]).
- R(j) = XOR over k>=j of W(m-k,s[k]) XOR W(m-1-k,s[k]).

After removing these contributions and reversing the m-j trailing zero transitions, the required insertion syndrome is
D(i,j) = A^(-(m-j))(delta XOR L(i) XOR R(j)).
The two inserted bytes must satisfy D(i,j)=W(j-i+1,x) XOR W(0,y).

For every distance d=1..511 the initializer finds a full-rank 16-bit projection of this 48-bit map of 16 unknown bits. It builds two byte-indexed inverse tables. If any projection cannot be found, initialization fails rather than skipping cases. Every pair of insertion gaps is visited; two table reads determine its sole possible byte pair, then all 48 bits are checked. The inner loop walks j backward using
D(i,j-1)=A^-1 D(i,j) XOR (B(s[j-1]) XOR A^-1 B(s[j-1])).
This avoids a search over all 65,536 byte pairs per position. Equal adjacent bytes can produce redundant insertion positions; a first inserted byte equal to the preceding received byte can be shifted left without changing the resulting payload. Skip only such duplicates. Recompute both complete CRCs for every candidate; reject if a second distinct payload matches. The Python wrapper rechecks both with binascii and compares the unique result with the known reference only afterwards.

The initial local Linux C benchmark used 1,000 pseudorandom and 25 repeated/patterned two-deletion cases, plus 20 arbitrary checksum cases. All 1,025 deletion cases returned the original payload uniquely. Median native call 0.903 ms; max 1.706 ms; initialization 6.22 ms. Windows performance and actual capture recovery counts are still unknown. The full PC regression and EXE build remain local tasks.
