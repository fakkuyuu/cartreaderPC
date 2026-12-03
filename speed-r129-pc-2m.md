# PC 2 Mbps speed experiment (separate from round 129 size candidates)

Base: a41957d5faa38f97363dea6d0c1e51fc7777aa7c (round 128: 188522 B Flash / 5008 B static RAM; baseline only).
Scope: common raw GB2M retry frame sender for N64, GBA, MD, SNES and synthetic benchmark. No standalone SD, host protocol, Config.h or frame format changes.

- Inline the equivalent CRC16-CCITT-FALSE byte update in the hot path only; use explicit byte expressions for the 8-bit AVR. General CRPC CRC function unchanged.
- Replace the two-byte range loop with two ordered writes and two CRC updates. Replace the 16-bit word loop counter with an 8-bit wrap counter, terminating at 128 words for 256-byte frames and 256 words for each 512-byte chunk. Retain the two independently addressed chunks of 1024-byte frames.
- No change to the bus callbacks, NOPs, payload ordering, CRC coverage, GB2M magic, block/round headers, termination markers, ACK/retry masks, final N64 handoff, or baud switching.

Review: all 16,777,216 CRC16 state/byte inputs matched the original algebra and an independent bitwise polynomial reference. Exact payload length and callback chunk geometry verified for 256/512/1024-byte frames. No additional static RAM/heap allocation introduced. AVR instruction count, Flash size and actual speed are not measured. Ordinary CI intentionally skipped on this experimental push.

## A/B hardware check (same HW3, cable, PC tool, baud, frame size and cartridge)
1. Build the exact base and this branch with the same toolchain/Config.h; record Flash/static RAM and run local PC regression tests.
2. Run the existing 1 MiB transmit/2M retry benchmark (compareRetry), repeat at least three times. Compare retry stream_us, payload_us and reply_us, not only wall-clock time. 8N1 wire maximum is 200000 B/s before framing; 512-byte data frames contain 12 bytes overhead plus window acknowledgements.
3. Dump known GBA, N64, ordinary MD and SNES carts; compare full SHA-256 and CRC32 against the baseline/known good images. For GBA include 32 MiB EEPROM padding; for N64 verify final handoff and close.
4. Test each negotiated supported frame size and retransmission cases; accept only if exact file integrity and no extra retry/errors with repeatable improvement. Do not alter the stable size branch or publish until verified.
