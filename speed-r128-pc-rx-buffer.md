# Windows serial RX queue A/B experiment

Base: 9df0ee145e63c5f8c01cae795167d69fbb1919bd (batch-read experiment).
Branch: experiment/speed-r128-pc-rx-buffer.
Companion firmware unchanged: 69ca4d91be6436e0468255ec64eb13f8822052e5.
The 1024 B batch read was rejected for speed (three-run medians:
53.596 -> 55.081 s; retries 2358 -> 2281; deficit 2452 -> 2374 B;
reads 613646 -> 9605; reader reply wait 0.411 -> 2.091 s).
Restore original read strategy (default 0) for this test.

Preserve all other keys in transfer_settings.json next to the EXE.
Explicitly set:
- gba_2m_read_size: 0
- gba_2m_frame_size: 512
- gba_2m_window_size: 262144
- serial_rx_buffer_size: 65536 (default for experiment)

The last setting supports 0 (original pySerial setup, no additional
SetupComm call), 65536, or 262144. Reconnect the COM port after changing
this setting. No restart/rebuild needed between buffer sizes.

pySerial 3.5 serialwin32.py open() requests 4096-byte RX/TX queues.
After open and before application-level serial I/O, request larger RX
queue through Windows SetupComm with TX request fixed at 4096. Check
the BOOL return rather than pySerial's set_buffer_size() which discards it.
This uses pySerial's pinned Windows backend handle. Windows may accept
but ignore the recommendation: actual_capacity=unknown. Non-Windows or
unavailable API leaves original queue setup unchanged. Rejection logs
the Win32 error and does not abort the connection. The setting is
port-wide, not exclusive to GBA. It does not modify USB bridge hardware
buffer size. No registry changes or extra polling in the receive loop.

References:
https://github.com/pyserial/pyserial/blob/v3.5/serial/serialwin32.py
https://learn.microsoft.com/windows/win32/api/winbase/nf-winbase-setupcomm

Compare three dumps with 65536 against original (0), same reader,
cable, port, ROM, firmware and EXE; test 262144 only if useful.
Save the [Serial RX buffer] connection log (status=accepted or rejected)
and [GBA 2M] PC read size=0 B line. Compare end-valid byte deficits,
total deficits, retransmits, read count and elapsed. Require CRC32
64767B34 and SHA256
708b89f43fcc08b250897cab488efd5720e6fe341604c008cf8c24181221d132.
An accepted request is not proof of a larger actual queue.

No firmware, CRC, retry, wire format, baud, idle deadline, size branch
or RAM CRC changes. Added mock tests for setting validation and checked
SetupComm behavior; real Windows driver behavior and full PC suite
remain unverified. No Actions requested.
