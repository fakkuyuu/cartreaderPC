import unittest

from cartreader_pc import TransferLog


class TransferLogTests(unittest.TestCase):
    def test_all_transports_and_reader_labels(self):
        for label in ("GBA", "SNES", "MD", "N64", "PCE", "WS", "Common", "Other"):
            with self.subTest(label=label):
                details = "".join(f"[{label} 2M {kind}] {stats}\n" for kind, stats in (
                    ("host profile", "ready_timeouts=0 reply_rounds=3"),
                    ("RX profile", "data_crc_reject=246"),
                    ("host interval", "receive_round_us=5482770"),
                    ("fast handoff", "startup_us=33622"),
                    ("common fast", "active=1 window_writes=2"),
                    ("native RX", "active=1 calls=33158"),
                    ("native RX", "active=0"),
                    ("native double", "active=1 eligible=15"),
                    ("CRC32 inline", "attempted=254 recovered=253 fallback=1"),
                    ("CRC32 repair", "queried=3"),
                    ("repair host", "overlap=1"),
                    ("profile", "payload_us=8"),
                    ("AVR word", "direct=1"),
                    ("RAM CRC", "active=1"),
                    ("fast", "mode=48"),
                    ("repair capture", "retries=1"),
                    ("RX trace", "initial_missing=2"),
                ))
                summary = (f"[{label} 2M] Validated 1048576 bytes, retransmitted 1 blocks, 5.701 s\n"
                           "[Transfer complete]\t1048576\t5.701\t179.6\n"
                           "[SAVED] ROM.sfc\n[VERIFY] CRC32=7EE385A7  SNES-CHECKSUM=D93F OK\n")
                view = TransferLog()
                self.assertEqual(view.present(details + summary, False), summary)
                self.assertEqual(view.present(details + summary, True), details + summary)

    def test_reader_splits_and_progress(self):
        for label, transport in (("PCE", "GBA"), ("WS", "MD")):
            raw = (f"[[{label} 2M] request baud=2000000 transport={transport}\r\n"
                   f"[{label} 2M] active=1 baud=2000000 wire_mode=46 frame=512 window=65536 "
                   "ram_crc16=1 inline_crc32=1\r\n*******************]\r\nPress Button...")
            for width in (1, 3, 7, 32, 63, 64, 65, len(raw)):
                for detailed in (False, True):
                    with self.subTest(label=label, width=width, detailed=detailed):
                        view = TransferLog()
                        output = "".join(view.present(raw[i:i+width], detailed)
                                         for i in range(0, len(raw), width))
                        self.assertEqual(output, raw if detailed else "[*******************]\r\nPress Button...")

    def test_normal_progress_and_switch_between_dumps(self):
        view = TransferLog()
        setup = ("[N64 2M] Starting CRC16 transfer with selective retransmission\n"
                 "[N64 2M] Frame size 512 B, reply window 524288 B\n"
                 "[N64 2M] Frame overhead 10 B\n"
                 "[N64 2M] COM port set to 2000000 baud\n"
                 "[N64 2M] Reader confirmed at 2000000 baud\n")
        self.assertEqual(view.present(setup, False), "")
        self.assertEqual(view.present(setup, True), setup)
        self.assertEqual(view.present("[***", False), "[***")
        self.assertEqual(view.present("[N64 2M] Reader handoff marker received; acknowledgement sent\n]\n", False), "]\n")
        self.assertEqual(view.present("[N64 close] file flush complete after 0.001 s; finalize=True\n", False), "")
        self.assertEqual(view.present("Select on reader or PC: _", False), "Select on reader or PC: _")

    def test_preserve_failures_fallbacks_and_unrelated_output(self):
        raw = ("[MD 2M native RX] active=0 reason=missing DLL\n"
               "[GBA 2M native double] active=0 reason=init failed\n"
               "[GBA 2M repair failure] first_fault=9\n"
               "[SNES 2M native RX failure] calls=20\n"
               "[SNES 2M] Failed while receiving\n"
               "[GBA 2M RX trace] Could not save diagnostic: disk full\n"
               "[GBA 2M repair capture] incomplete; not saved\n"
               "[WS 2M] declined; using normal PC transfer\n"
               "[2M] ready timeout; using normal transfer\n"
               "[MD 2M] Falling back to normal transfer for this dump only\n"
               "[N64 close] file left incomplete after 0.3 s; finalize=False\n"
               "[SAVED] folder/[GBA 2M host profile] text.gba\n"
               "[SD result] ROM OK bytes=1048576\n[自動吸出し] 自動吸出し完了: ROM\n")
        self.assertEqual(TransferLog().present(raw, False), raw)
