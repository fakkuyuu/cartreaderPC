# SNES / N64 / MD speed phase 3

Parent: 363282965bdf85dd8252df00c1999c50575dd3ee.
Phase 2 hardware results, Validated interval:
- SNES Super Mario RPG 4 MiB, 2 runs, 22.233 s (184.2 KiB/s), 21 retries mean.
- N64 Power League 64 8 MiB, 3 runs, 45.3903 s (180.5 KiB/s), 35 retries mean.
- MD Batman Forever 4 MiB, 2 runs, 29.0155 s (141.2 KiB/s), 17.5 retries mean.
- MD Sonic 512 KiB: phase 2 not measured; phase 1 3.635 s (140.9 KiB/s).
All tested ROMs matched the database and previous SHA256; MD internal
checksum and SNES SAVE also matched. N64 had one 450 ms end timeout.
MD's retransmission-inclusive AVR payload throughput fell from about
173 to 147 KiB/s despite repair eliminating most retransmissions.
Do not conflate MD titles or compare the old inconsistent UI timer.

Modes 48/49/51 extend phase 2 SNES/experimental SNES/N64 to 1024
blocks / 512 KiB, with the proven 132-byte mask direct UART receive
and paced ACK. Keep the full ready marker and original N64D/N64A
handoff; restore RXCIE0 after consuming the final zero mask and before
sending N64D. This is necessary because the old N64 handoff uses
Serial.available/read. Host still validates a whole window before
writing either 256 KiB half and ACKing. Existing 450 ms initial-silence
deadline remains; 100 ms after receipt of data only in wide modes,
matching tested GBA behavior. N64 progress updates once per larger
window; do not change cartridge timing. Refusal falls back to 44/45/47,
then 40/41/43, then legacy. GBA options and source sender retained.

Mode 50 retains 64 KiB MD window, 128 checksum slots and exact phase-2
wire format. New MD-only direct sender programs upper address ports
once per 512-byte aligned block, increments only low address, inlines
GPIO reads, keeps one local big-endian checksum sum and commits once
per block. The read-strobe order, first PINA then PINC, one setup NOP
and six access NOPs are unchanged. Upper address ports are updated
while read strobes are inactive; timing and actual hardware data must
be tested, not assumed. Legacy callback is retained for mode 46
(and 42/14). After the 256-word direct loop, finishRetryBlock_MD
advances the legacy address to the block end and applies the existing
header exclusion and retry replacement. No extra wide checksum
allocation. Only eligible ordinary MD ROMs reach mode 50. Disabled or
refused direct mode reverts to phase 2 in the same firmware.

Settings (preserve other keys including GBA Hybrid, previous
phase-2 flags, native DLLs and Codex's speed display fix):
```json
{
  "snes_2m_wide": true,
  "n64_2m_wide": true,
  "md_2m_direct": true
}
```
Defaults false. Wide false selects phase 2 64 KiB; direct false
selects phase 2 MD generic sender. No Actions. Build HW3 and HW5,
measure Flash and static RAM, run complete PC regression/EXE self-test
and review AVR disassembly of sendMdInlineCrc32FastFrame (especially
register spills and actual GPIO order). Native RX ABI 3 and repair
DLL unchanged. Run 3 or more matched A/B dumps for all FOUR ROMs:
Mario RPG, Power League 64, Sonic, Batman Forever. Also GBA ROM/SAVE
and normal SNES/N64 handoff/MD internal checksum. Check negotiated
mode 48/49/51/50, RAM gap, retries, repair counts, UART errors,
Validated time, AVR payload_us/reply_us/stream_us, hashes. The direct
MD sender is an experiment; if it fails hashes or underperforms,
disable it. Goals 186+ SNES/N64, improve MD payload throughput toward
the UART limit. No measured phase-3 speed claim. Added synthetic
wide tests; complete tests and firmware compilation not performed here.
