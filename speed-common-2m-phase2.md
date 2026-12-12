# SNES / N64 / MD acceleration phase 2

Base: d4559a60e232d5ecfb41323edb43e35285033ee1 (phase 1).
Hardware phase 1: eight validated ROMs, all DB CRC32 and repeated
SHA256 matched. Mean Validated seconds: Power League 64 51.7745
(8 MiB); Sonic 3.635 (512 KiB); Batman Forever 28.326 (4 MiB);
Super Mario RPG 25.417 (4 MiB SA1). Initial missing frames were
about 10-13%; actual byte deficits about 0.02-0.03%.
MD payload throughput (including retransmitted payload) is about
173 KiB/s for both titles; SNES/N64 are near raw UART payload limit.

Modes 44/45/46/47 correspond to 40/41/42/43. Use the tested GBA
mode-39 wire encoding: 522-byte data frame, 6-byte end, absolute
header CRC16 plus independent payload CRC32, exact successor and
dual-CRC unique repair. Initial ready marker remains full legacy
12-byte frame. Keep the phase-1 64 KiB / 128-block window so no
extra MD checksum slots or direct UART RX are needed. 20-byte ACKs
fit the Arduino RX ring and are written in one operation (no
GBA 132-byte pacing). Existing N64D/N64A handshake, progress and
fallback before payload remain; no GBA fast startup or GB2F
handoff on common modes. The existing repair engine, native solver
and Hybrid receiver work on the same short frames with an explicit
common mode guard. Do not use GBA settings to enable common repair.
Native DLLs are unchanged (RX ABI 3); native load failure retains
Python receiver/repair. Error, timeout and CRC checks remain.
Allocate CRC32 table only when sampled gap >=2048 B and keep >=1024 B
after allocation; free on refusal or completion, including N64
ready-timeout fallback. Refusal cascades to phase 1 and then legacy.

MD also replaces the two per-word checksum accumulations with one
block sum and performs subtract/replace/add once per 512 B block.
Commit pending sum before next begin/round and after romRetry2M
returns, before freeing the table. The first 512-byte header
is excluded at commit (word address after that block = 256).
Preserve big-endian words, address/GPIO/NOP sequence, and checksum
replacement for any sparse retry. This optimization also applies
to phase-1/legacy MD transport in the new firmware; compare MD
phase 1 original firmware separately if isolating its effect.

## Build / measurement

Keep all GBA settings and local speed display fix. Build HW3/HW5,
report Flash/static RAM and sampled gaps; full PC regression and EXE
self-test; no Actions. Reuse matching ABI 3 DLLs. Preserve existing
per-console gates and enable the following in transfer_settings.json:

```json
{
  "snes_2m_fast": true,
  "n64_2m_fast": true,
  "md_2m_fast": true,
  "snes_2m_crc32": true,
  "n64_2m_crc32": true,
  "md_2m_crc32": true,
  "common_2m_native_rx": true,
  "common_2m_native_double_repair": true
}
```

All new keys default false. CRC32 false selects phase 1; fast false
also refuses phase 1 and selects legacy. Native settings only affect
common short repair modes. N64 benchmark gating and SNES special
eligibility stay as before. No change to standalone, SAVE or GBA
mode negotiation. Compare all four ROMs separately, at least three
runs each, use Validated and AVR payload times consistently.
Require same DB CRC32, repeated SHA256, MD internal checksum OK,
SNES checksum, N64 handoff, ROM+SAVE and GBA regression.
Log repair recovery counters, remaining retries, native RX profile
and min_window_gap. Check that mode 44/45/46/47 was negotiated (low
RAM can fall back). Phase 2 is experimental, not a measured speed
claim. 512 KiB expansion remains a separate phase, particularly
MD needs larger checksum state. Verify native and Python repair
separately if hardware errors occur.

Added host tests for short-frame repair, forced retry at high bitmap
bit, crossing a 1024-block boundary, partial tail, N64 handoff, Hybrid
lifecycle and invalid mode guards. Independent MD checksum model
and compact header arithmetic checks performed here; full Python
suite and AVR compile/real tests not executed in this environment.
