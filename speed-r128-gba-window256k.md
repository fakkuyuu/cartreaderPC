# GBA 128/256 KiB window experiment

Base: d5c563f927788492017fc634655dc117c8283949 (64 KiB hardware-tested; common byte bitmap, 100 ms GBA idle).
Branch: experiment/speed-r128-gba-window256k.
User result: same build/EXE median 32 KiB 54.125 s / 151.4 KiB/s,
64 KiB 53.563 s / 152.9 KiB/s, CRC32 and SHA256 identical.

Extend modes 16..20 (16, 32, 64, 128, 256 KiB at 512 B/frame),
falling back only on explicit rejection before raw baud switch.
Keep the tested default 65536; set gba_2m_window_size to 131072
or 262144 explicitly. Also supports 8192, 16384, 32768, 65536.
Mode 0 and other consoles retain original negotiated windows.

Widen window, count and bit-offset indexes to 16 bits. The 8-bit
mask-byte count and reply length remain safe (max 64 and 68).
Keep the same bitmap parser, sender, CRC16, host frame parser,
retry limit, and timeout. New reply packets are 36 and 68 bytes.
The reply reader drains Serial as bytes arrive; 68 bytes exceeds a
typical 64-byte Arduino RX ring, so verify real hardware carefully.
Bad, truncated or out-of-window replies still fail closed.
No new payload buffer; maximum local mask 64 B and reply 68 B,
96 B combined array growth vs 64 KiB build; actual stack/Flash unknown.

JS checked 1023 initial-mask counts and 350592 one-bit boundary cases.
Python regression tests cover 256/512-block windows, high bits,
all missing blocks, partial tail, exact offsets and CRC16 of replies.
No Python execution, AVR build, EXE build, Actions or hardware testing here.
No RAM CRC experiment or changes to size-reduction branch.

Build both firmware and EXE. Compare 65536 (same-build baseline),
131072, 262144, three repetitions each, same 512 B frames and ROM.
Record Flash, RAM gap, reply rounds, retransmits, timeout and payload/reply
timings, SHA256/CRC32. Check for longer reply failure at 256 KiB.
If larger windows bring no reliable benefit, retain 64 KiB or best setting.
