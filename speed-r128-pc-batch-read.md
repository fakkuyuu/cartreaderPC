# GBA 2M PC batch-read A/B experiment

Base: 1e5093177443e4823cab5cd7b1cc3e425296d0e5 (PC RX diagnosis).
Branch: experiment/speed-r128-pc-batch-read.
Companion unchanged firmware: 69ca4d91be6436e0468255ec64eb13f8822052e5.
Same 2 Mbps, 512-byte frames, 262144-byte reply window, existing 100 ms
post-receive and 450 ms initial protocol idle deadlines. No firmware,
RAM CRC, size branch, serial driver buffer, CRC, or wire protocol changes.

Set the optional `gba_2m_read_size` integer in the existing
transfer_settings.json next to the EXE (preserve all other keys):
- 0: original wire.read(wire.in_waiting or 1), existing 20 ms read timeout.
- 512: request 512 bytes per serial read.
- 1024: request 1024 bytes per serial read (default for this experiment).

Both batch modes use a 6 ms serial read timeout, so the last partial
batch does not wait the old 20 ms. This is separate from the unchanged
100/450 ms protocol idle deadlines. Reads may return less than the
requested size. Ready negotiation and non-GBA modes retain the original
read strategy and 20 ms timeout; previous baud and timeout are restored
on exit. A setting is read per transfer; no EXE rebuild between settings.
The log reports selected read size and timeout, with existing RX counters.

Compare 3 dumps per setting, same reader, cart, USB port and cable;
do not combine with driver buffer changes. Baseline: 53.596 s, 2358
resends, 2452 bytes deficit (three-run medians); latest run 53.808 s,
2394 resends, 2509 B deficit, 614859 reads, max 159 B. Require identical
CRC32 64767B34 and SHA256
708b89f43fcc08b250897cab488efd5720e6fe341604c008cf8c24181221d132.
Compare elapsed time, read_chunks, average returned size, deficits,
retry counts, end_timeouts. Reduced calls alone do not establish the
cause of missing bytes. Batch reads could add end-of-round latency or
change scheduling. Short serial timeout is part of this experiment.

Added regression cases for split data/next-frame boundaries, exact
CRC collision, short tails, missing end, unchanged ACKs and non-GBA
read strategy, and restoration of serial settings. Hardware/EXE build
and Python regression suite not run here; no Actions requested.
