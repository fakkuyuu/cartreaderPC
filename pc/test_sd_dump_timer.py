import unittest
from sd_dump_timer import SdDumpTimer


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class SdDumpTimerTests(unittest.TestCase):
    def setUp(self):
        self.clock = Clock()
        self.timer = SdDumpTimer(self.clock)

    def feed(self, at, text):
        self.clock.now = at
        return self.timer.feed(text)

    def arm(self):
        self.feed(1, "[Storage Mode] SD\r\n")
        self.feed(2, "[+] Read ROM\r\n")

    def test_sd_timing_uses_receive_not_menu_or_verification(self):
        self.arm()
        self.feed(3, "Saving to N64/ROM/TEST/1...\r\n")
        self.feed(8, "[")
        self.feed(9, "[LED Activity]\tblinking\n")
        self.feed(20, "*****")
        self.feed(25, "**************")
        self.assertAlmostEqual(self.feed(38.352, "]\r\n"), 30.352)
        self.assertIsNone(self.feed(42, "Checksum: OK\r\n"))
        self.assertIsNone(self.feed(60, "Press Button...\r\n"))

    def test_pc_mode_and_save_read_do_not_arm(self):
        self.feed(1, "[+] Read ROM\r\n")
        self.feed(2, "[")
        self.assertIsNone(self.feed(3, "*" * 19 + "]\r\n"))
        self.arm()
        self.feed(4, "[+] Read Save\r\n")
        self.feed(5, "[")
        self.assertIsNone(self.feed(6, "*" * 19 + "]\r\n"))

    def test_fragmented_action_and_final_bar(self):
        self.feed(1, "[Storage Mode] S")
        self.feed(2, "D\r\n[+] Read R")
        self.feed(3, "OM\r\n[")
        self.feed(4, "*" * 18)
        self.assertEqual(self.feed(7, "*]\r\n"), 4)

    def test_cancel_disconnect_new_menu_and_reset_discard(self):
        for message in ("[CANCELLED]\n", "[Disconnected.]\n", "[+] Read Save\n",
                        "[+] Reset\n", "Error: read failed\n", "[SD Browser] list begin\n"):
            with self.subTest(message=message):
                self.arm()
                self.feed(3, "[")
                self.feed(4, message)
                self.assertIsNone(self.feed(5, "*" * 19 + "]\n"))
        self.arm()
        self.feed(3, "[")
        self.timer.reset_operation()
        self.assertIsNone(self.feed(5, "*" * 19 + "]\n"))

    def test_mode_switch_and_failed_sd_selection(self):
        self.feed(1, "[Storage Mode] SD init failed; PC retained\n")
        self.feed(2, "[+] Read ROM\n[")
        self.assertIsNone(self.feed(3, "*" * 19 + "]\n"))
        self.arm()
        self.feed(3, "[")
        self.feed(4, "[Storage Mode] PC\n")
        self.assertIsNone(self.feed(5, "*" * 19 + "]\n"))

    def test_incomplete_and_second_bar_not_reported(self):
        self.arm()
        self.feed(3, "[")
        self.assertIsNone(self.feed(4, "*" * 18 + "]\n"))
        self.arm()
        self.feed(3, "[")
        self.assertEqual(self.feed(4, "*" * 19 + "]\n"), 1)
        self.feed(5, "[")
        self.assertIsNone(self.feed(6, "*" * 19 + "]\n"))

    def test_never_invent_time_from_one_buffer_or_filename(self):
        self.arm()
        self.assertIsNone(self.feed(3, "[" + "*" * 19 + "]\n"))
        self.arm()
        self.feed(3, "Saving to GBA/ROM/[game]\n")
        self.assertIsNone(self.feed(4, "*" * 19 + "]\n"))

    def test_next_rom_can_be_measured(self):
        self.arm()
        self.feed(3, "[")
        self.assertEqual(self.feed(4, "*" * 19 + "]\n"), 1)
        self.timer.reset_operation()
        self.feed(10, "[+] Read ROM\n")
        self.feed(11, "[")
        self.assertEqual(self.feed(14, "*" * 19 + "]\n"), 3)


if __name__ == "__main__":
    unittest.main()
