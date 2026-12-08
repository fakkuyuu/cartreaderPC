import unittest

from transfer_timing import begin_2m, finish_2m, elapsed_transfer


class TransferTimingTests(unittest.TestCase):
    def new_entry(self):
        return {"transfer_start": None, "transfer_bytes": 0,
                "transfer_last_time": None, "transfer_last_bytes": 0}

    def test_single_window_includes_receive_time(self):
        entry = self.new_entry()
        begin_2m(entry, 100.0)
        self.assertEqual(entry["transfer_last_time"], 100.0)
        entry["transfer_bytes"] = 262144
        finish_2m(entry, 262144, 1.466)
        self.assertEqual(elapsed_transfer(entry, 101.732), 1.466)
        self.assertAlmostEqual(256 / elapsed_transfer(entry, 101.732), 174.6, places=1)

    def test_multi_window_and_close_delay(self):
        entry = self.new_entry()
        begin_2m(entry, 50.0)
        entry["transfer_bytes"] = 524288
        entry["transfer_last_time"] = 55.0
        entry["transfer_last_bytes"] = 524288
        begin_2m(entry, 56.0)
        self.assertEqual(entry["transfer_start"], 50.0)
        self.assertEqual(entry["transfer_last_time"], 55.0)
        entry["transfer_bytes"] = 8388608
        finish_2m(entry, 8388608, 43.9)
        self.assertEqual(elapsed_transfer(entry, 99.0), 43.9)

    def test_short_write_is_not_marked_validated(self):
        entry = self.new_entry()
        begin_2m(entry, 1.0)
        entry["transfer_bytes"] = 512
        finish_2m(entry, 1024, 0.1)
        self.assertNotIn("transfer_2m_elapsed", entry)
        self.assertEqual(elapsed_transfer(entry, 2.0), 1.0)

    def test_no_ready_fallback_keeps_legacy_timing(self):
        entry = self.new_entry()
        # No raw-ready acknowledgement: begin_2m is never invoked.
        self.assertIsNone(entry["transfer_start"])
        entry["transfer_start"] = entry["transfer_last_time"] = 10.0
        entry["transfer_bytes"] = 1024
        self.assertEqual(elapsed_transfer(entry, 12.0), 2.0)

    def test_unstarted_and_clock_floor(self):
        entry = self.new_entry()
        finish_2m(entry, 0, 1.0)
        self.assertNotIn("transfer_2m_elapsed", entry)
        begin_2m(entry, 3.0)
        entry["transfer_bytes"] = 512
        finish_2m(entry, 512, 0.0)
        self.assertEqual(elapsed_transfer(entry, 3.0), 0.001)


if __name__ == "__main__":
    unittest.main()
