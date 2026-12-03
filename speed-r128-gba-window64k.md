# GBA 64 KiB window and compact reply bitmap experiment

Base: 36f8eac2b2c582c8b6076b196b4cf07fc21cce66 (hardware-tested 32 KiB, 100 ms PC idle timeout).
Branch: experiment/speed-r128-gba-window64k.
User result for 32 KiB: 54.688 s / 149.8 KiB/s median, 702 replies,
1.414 s reply wait, 2369 retransmissions; Flash +966 B vs 16 KiB.

Use a single byte-oriented bitmap parser and round loop instead of the
previous duplicated <=32-block and 64-block paths. Mode 18 opts into
128 blocks of 512 B (64 KiB). Explicit rejection falls back 17, 16, 0.
Configure gba_2m_window_size to 8192, 16384, 32768 or 65536.
Older firmware gets at most its explicitly requested supported mode.
Old packet sizes are unchanged; mode 18 sends a 20-byte reply:
A7, round, 16 little-endian bitmap bytes, CRC16.
Validate CRC, round, exact packet length, and all bits outside actual
window (including a zero-bit ready ACK). Retain original payload sender,
frame parser, retry limit, callbacks and idle timeout. Only GBA mode
18 can negotiate 128 blocks. No extra payload buffer on AVR; local mask
16 B and reply packet 20 B (plus stack and compiler effects unmeasured).
New host defaults to 65536 on explicit negotiation.
RAM CRC16 and shared-frame-unroll experiments not included.

The goal is to recover Flash consumed by the duplicated mask paths,
not just add another large implementation. Measure 32768 on the new
build against the measured 32 KiB baseline first, then 65536 on the same
build. Compare three runs, CRC32/SHA256, payload/reply_us, retransmits,
timeouts, Flash and minimum RAM. 64 KiB may only save a fraction of a
second and is not guaranteed to improve. Since other consoles share
the mask loop, verify legacy 8 KiB/256 B and 1024 B frame paths and
SNES/MD/N64/benchmark before integration.

Source identity checked for payload sender and host frame parser.
JS checked 22144 individual-bit cases, 708608 individual-byte
validation cases, and initial mask/traversal for all counts from 0 to each
supported window. Python regression tests added (legacy packet bytes, full
128-bit mask, high bits and partial tail). Python/AVR builds, EXE, Flash
measurement, Actions and hardware tests not run here.
