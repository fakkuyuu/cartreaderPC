# GBA 2M RAM CRC16 lookup experiment

Base: `9b5d30ed41bf4a6dde9fc9f2cce8c1ba9e66db03` (full inline CRC16, frame-size-specific senders).
Branch: `experiment/speed-r128-gba-ram-crc16`.
Companion PC tool: `0253146a1d503c6f377049c4c0ce08fb67c3d2bd` (SD timer and host reply profile).

Only the GBA raw 2M 512-byte payload CRC lookup is changed. The 256-word
Flash table stays available for CRPC, frame headers, other frame sizes and
profiles. After a valid ready ACK the existing 528-byte PcLink request
buffer is borrowed at offset 16 for the 512-byte table. GBA raw callbacks
only access cartridge GPIO/padding state; no normal CRPC/progress/prefetch
callback is permitted while borrowed. Copy before stream timing; no extra
heap allocation or 512-byte static table. Normal protocol resumes after
the raw loop. No wire framing, CRC polynomial, read timing or retry change.

The compile-time specialized sender has no per-byte RAM/Flash selector.
The 16-bit load uses constant-size memcpy to avoid alias/alignment issues;
inspect AVR disassembly for inlining, register allocation and LD vs LPM.
Minimum sampled heap/stack gap is taken at transfer/window boundaries, NOT
a stack watermark or an exact minimum within callbacks. Report the result
only after normal baud is restored. The sample itself may add a small
amount of boundary overhead.

JavaScript exhaustively checked all 16,777,216 CRC state/byte combinations
with AVR little-endian RAM table bytes. No AVR compile, size measurement,
Actions or hardware test performed. No Config.h change. No integration
into the size-reduction branch.

Hardware test: same HW3 configuration, same Crash 8 MiB ROM, 512 B frames,
8192 B reply window, same EXE. Compare to base. Check SHA256/CRC32, payload
us divided by original + retransmitted blocks, end_timeouts, reply_us,
active=1 and min_window_gap. Check Flash/RAM and generated machine code.
Prior shared-frame-unroll experiment is intentionally not included.
