# GBA 256-byte frame / wide reply window experiment

Base: 1e5093177443e4823cab5cd7b1cc3e425296d0e5 (PC RX diagnosis).
Branch: experiment/speed-r128-gba-frame256-wide.
Both firmware and PC must be built from the resulting experiment commit.
Excluded experiments: RAM CRC, 512/1024-byte host batch reads, Windows
RX queue enlargement. No size-branch integration.

Use the existing transfer_settings.json next to the EXE. Preserve all
other keys, explicitly select:
- gba_2m_frame_size: 256
- gba_2m_window_size: 131072

For A/B using the same new firmware and EXE, select 512 and 262144
respectively for the prior 512-byte / 256 KiB setup; optionally compare
512 and 131072 to isolate equal byte windows. No rebuild for these settings.
Existing default frame and window settings remain 512 and 65536.

New normal-baud negotiation modes:
- 21: 256 B x 64 (16 KiB)
- 22: 256 B x 128 (32 KiB)
- 23: 256 B x 256 (64 KiB)
- 24: 256 B x 512 (128 KiB)

Request 24 down through 21, then existing modes 20..16 and legacy 0;
refusals must be explicit before switching baud. The PC accepts a
wide mode only for its exact configured frame size and a valid window
cap. Old PC tools reject new modes and use the existing fallback path.
An old firmware cannot negotiate the new modes and will fall back to
the legacy 8 KiB window when configured for 256-byte frames. Verify
actual negotiated sizes in the transfer log, not merely the settings.

The 256-byte sender already existed. No change to sender, GBA ROM
callbacks, CRC, next-frame boundary validation, 68-byte maximum reply,
64-byte mask, retry limit, 100 ms data idle deadline, file offsets, or
non-GBA profiles. Maximum window remains 512 blocks. End markers and
initial ready use existing formats. GBA 32 MiB padding uses word address
low byte >=128 and remains applicable to the two final 256-byte frames.

Baseline CRASH/7: 53.520 s, 2333 retries, 2440 B deficit, all valid end
markers, CRC32 64767B34, SHA256
708b89f43fcc08b250897cab488efd5720e6fe341604c008cf8c24181221d132.
Prior three-run medians: 53.596 s, 2358 retries, 2452 B deficit.
For 256-byte frames, compare retransmitted *bytes*, not only block counts.
Compare 3 dumps with the same reader/cable/ROM, payload_us, reply_us,
stream_us, deficits and hashes. Also verify a GBA 32 MiB ROM with known
hash (including required final padding if applicable) before adoption.

Added negotiation and synthetic 256-byte large-window tests, including
dropped bytes, high mask bits, partial final windows, offsets, all bits
missing. AVR build, full PC regression, compatibility hardware and
throughput remain to be verified. No Actions requested.
