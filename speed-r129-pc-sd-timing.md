# PC-only SD dump timer

Base: a41957d5faa38f97363dea6d0c1e51fc7777aa7c (round 128 integration). No changes to Cart_Reader/ or Config.h, no changes to the CRPC protocol or PC storage writes, no Actions requested.

Use the same PC tool binary for both baseline firmware and experimental firmware:
- Baseline: a41957d5faa38f97363dea6d0c1e51fc7777aa7c
- SD experiment: 20b994a96647346a2c9dbdf922cec456bbe2718c
- PC 2M experiment: ffdf7377c00e4c4e70e1462bde6b5308b3f9d0de (optional; SD timing is independent).

Select SD as storage destination in the PC tool and run Read ROM. For the existing standard 20-step ROM progress bar, the receive worker timestamps the opening '[' and final ']' using a monotonic high-resolution host clock, before GUI processing. Example log: `[SD dump time] 148.352 s (progress interval; host clock)`. The transfer status also shows SD elapsed seconds, and OSCR_LOGPC.txt records the line.

This is the first complete progress interval only, not a firmware timer, not a file-close or CRC verification result. It excludes pre-read setup and post-progress padding, sync and verification where those occur. It does not measure subsequent bars or ROM paths without the standard bar. USB/host/display latency can affect it; use the same PC/cable/SD/cart and repeat at least three times. Compare ROM hashes/CRC separately. No PC tool binary or real hardware result is included.

Local source tests: `python -m unittest discover -s pc -p "test_sd_dump_timer.py" -v`. Full PC regression/packaging and physical-reader confirmation remain for Codex. This branch can be built as a PC-only update; use exact firmware binaries from the separate branches above.
