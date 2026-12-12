# GBA 2M post-receive idle timeout A/B

Base: 0253146a1d503c6f377049c4c0ce08fb67c3d2bd (PC reply profiling and SD progress timer).
Branch: experiment/speed-r128-pc-gba-idle100.
Companion firmware: 66475063ce78b4bde011e918840a391a17b06a7c
(GBA RAM CRC16 experiment, or keep any fixed GBA retry firmware unchanged).

Change only GBA payload rounds: after receiving at least one byte,
wait 100 ms for additional bytes instead of 450 ms. A completely silent
round and the ready handshake retain the existing 450 ms timeout.
Other profiles retain 450 ms. CRC16, frame-boundary validation, retry
masks, retry limit, baud and frame/window sizes are unchanged.
The shorter timeout is experimental: host scheduling delays could
cause premature retries or failures. Do not reduce integrity checks.

The host profile reports short_idle_timeouts, data_idle_ms and the sum
of the applicable nominal idle deadlines, not measured UART wait time.
For 10 post-data timeouts, nominal improvement is 3.5 s if retries do
not increase. Test identical firmware, cartridge, port and settings.
Compare complete speed, retransmitted blocks, reply_us, timeout counts,
SHA256 and CRC32/DB result over several repetitions.
No firmware files changed; no Actions, EXE or hardware test performed.
