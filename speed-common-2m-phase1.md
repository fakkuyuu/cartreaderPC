# SNES / N64 / MD shared 2M acceleration, phase 1

Base: 15945077737507b39e1e07dc617c54174370016f (accepted GBA Hybrid).
The three new opt-in modes use the same 512-byte data frame, absolute
header, CRC16, successor boundary checks and selective retransmission
as the original modes. New modes 40 (SNES), 41 (SNES experimental),
42 (MD), 43 (N64) negotiate 128 blocks / 64 KiB, with a 16-byte bitmap.
The ready marker is still the original full header; the RAM table and
fast sender are enabled only after the ready ACK. The sender keeps the
existing GPIO callbacks, byte order and cartridge timing. All payload
and header CRC16 uses the idle CRPC buffer at data+16, reusing 512 bytes.
Only the end marker's last byte clears TXC before the round flush.
N64D/N64A, N64 adapter benchmark gating, progress callbacks, SNES
experimental eligibility, MD header checksum exclusion, and all
legacy cartridge/SD paths are retained. No new CRC32 wire format yet.

MD's 16 checksum slots cannot be reused for a 128-block window.
Allocate 128 uint16_t slots only during eligible MD PC ROM dumping,
only if the sampled heap/stack gap is at least 2048 before allocation
and 1536 after. Free immediately when the transfer returns. The old
16-slot array remains the fallback. A wide allocation with a legacy
8 KiB negotiated window is also safe: the table is cleared each
round zero, and every frame in that window has a unique slot.
An additional pointer costs static RAM. Verify both HW3/HW5 build size
and actual RAM margin; no measured size or speed is claimed yet.

The PC commits validated 64 KiB windows in one existing bounded
commit_2m_window write, before sending the zero mask. The old 8 KiB
mode retains the original per-block write path. RX profile is emitted
for all three consoles (both fast and legacy), including deficits and
missing/retry counts. The original 450 ms non-GBA idle deadline is
unchanged. Native RX/CRC32 repair and Hybrid remain GBA only.

## Build / A-B

Build HW3 and HW5 firmware, compile matching PC EXE, run full PC
regression and EXE self-test locally. Keep the previous speed-display
fix and ABI 3 DLL. Do not trigger Actions. Use the same firmware and
EXE for opt-in comparisons. In transfer_settings.json, preserve all
existing keys and set:

```json
{
  "snes_2m_fast": true,
  "n64_2m_fast": true,
  "md_2m_fast": true
}
```

Each key defaults false. Setting false explicitly refuses the new mode
and the firmware retries original mode 11/13/14/15 at the normal baud.
Existing retry enable settings still apply, and N64 never bypasses the
adapter benchmark gate. Old hosts refuse unknown modes because open
handles start at 1 and unknown mode requests resolve to handle 0.
If RAM is insufficient the new mode is not offered.

Keep GBA Hybrid settings unchanged. Measure at least 3 dumps per
console per mode with the same cartridge, reader, cable and EXE.
Record frame/window, Validated time, resends, RX deficit, host/AVR
profiles, CRC32/SHA256, MD checksum and N64 final handoff. Compare
against independently verified legacy ROMs (not just repeat hashes).
First test ordinary LoROM and HiROM, known standard N64 cartridge and
ordinary MD. Verify GBA, SAVE, auto-dump, SD mode and fallback;
special SNES mappings must be separately validated before wider rollout.
If fast mode is not negotiated check the RAM gap and benchmark gating.

This is phase 1, not a claim of 180 KiB/s. After real measurements,
prioritize each console's sender/GPIO bottleneck and evaluate larger
windows and CRC32 loss repair independently. Added synthetic host
tests for mode negotiation, high retry bits, partial last window,
write-before-ACK, failed writes and N64 handoff. Full firmware and
Python integration tests are not executed in this environment.
