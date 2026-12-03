# GBA 32 KiB reply window experiment

Base: b03a1ec838e300bf0943707e892ab0513d5b177a (hardware-tested 16 KiB window; 100 ms host idle timeout;
128 restored full Flash CRC16 and frame-size-specific senders).
Branch: experiment/speed-r128-gba-window32k.

Mode 17 requests 64 blocks of 512 B. An explicit rejection falls back to
mode 16 (32 blocks), then original mode 0 (8 KiB window).
The host defaults to 32768 only with mode 17 and 512-byte frames.
With an older mode-16 reader, 32768 selects the supported 16384 fallback.
Set gba_2m_window_size to 8192, 16384 or 32768 in transfer_settings.json.
Other console profiles and legacy modes keep their existing windows.

The new 12-byte raw reply is magic A7, round, eight little-endian mask
bytes, CRC16 (little-endian, over the preceding ten bytes). The 64-bit mask
is split into two uint32_t halves on AVR. Ready acknowledgement requires
both halves zero. Each retry round rejects bits outside the actual window,
including a partial final window. CRC16, payload frame sender, host frame
parser, 100 ms GBA data-idle deadline and ten-round retry limit are retained.
No new full-window SRAM buffer. Added small stack/code cost is unmeasured.
The RAM CRC16 and shared-frame-unroll experiments are intentionally excluded.

Checks: source identity of the existing sender and host frame parser;
JavaScript verified all 4096 count/bit mask boundary cases and bit traversal.
Python regression tests added for high bits, partial final window, all 64
bits and negotiation settings. Python suite, AVR compilation, size and real
hardware remain untested here. No Actions and no size branch integration.

Test same HW3 configuration and 512 B Crash 8 MiB ROM, both 16 and 32 KiB
using the same new firmware and EXE, three times each. Compare CRC32/SHA256,
elapsed, retransmitted blocks, reply_rounds, end_timeouts, payload_us,
reply_us, observed minimum RAM and Flash. Baseline user report: 55.813 s /
146.8 KiB/s, 1250 reply rounds, 2.29 s reply wait at 16 KiB.
