# GBA 16 KiB reply window experiment

Firmware baseline: 9b5d30ed41bf4a6dde9fc9f2cce8c1ba9e66db03 (128 restored fast Flash CRC and frame-specific senders).
PC baseline: ccc21a0a84e64b93351464c35448a7e592c22273 (100 ms post-data idle timeout plus host profile and SD timer).
Branch: experiment/speed-r128-gba-window16k.

Mode 16 requests 512 B frames and a 32-block window. Legacy mode 0 remains
8 KiB. An older host explicitly rejects mode 16; the new reader then retries
mode 0 before any baud switch. New hosts never expand a legacy request.
The experimental new host defaults to 16 KiB only for mode 16 at 512 B.
Set "gba_2m_window_size": 8192 in the existing transfer_settings.json
to A/B test both window sizes with the same firmware and EXE. A non-512 B
frame setting or invalid window value rejects mode 16 and uses mode 0.
No changes to frame payload, GPIO reads, CRC, retry validation or other consoles.
The 8-byte CRC-checked 32-bit mask path already exists for 256 B frames.
No additional firmware window buffer; the host retains up to 16 KiB of
validated data. Rejected negotiations incur one extra normal-baud RPC.

Test 8 MiB Crash at 512 B and 100 ms, first 8192 then 16384 window.
Compare three runs each: elapsed, reply_rounds, end_timeouts,
retransmitted blocks, payload_us, reply_us and SHA256/CRC32.
Test legacy combinations, cancellation/failure, other console profiles.
New Python tests cover negotiation policy and high-bit retransmission
with a partial final window. Tests, AVR build, EXE build and real hardware
are not run here. RAM CRC and shared-sender unroll are not included.
No Actions or size-branch integration.
