"""Connected physical SD timing and conservative Auto completion regression."""
import tempfile
from pathlib import Path
import unittest
from batch_dump import BatchDump
from sd_dump_timer import SdDumpTimer, format_sd_transfer
from storage import Storage
from dump_result import DumpResult


class ConnectedSdTests(unittest.TestCase):
    def ready(self, target="SNES", save=True, expected=None, storage="SD"):
        b = BatchDump()
        b.begin(target, storage)
        b.phase = "rom_read"
        b.save = save
        b.save_expected_bytes = expected
        return b

    def sd_result(self, b, kind, size):
        b.on_line(f"[SD measure] {kind}")
        b.on_line(f"[SD transfer]\t{kind}\t{size}\t1000000\t500000")
        b.on_line(f"[SD result] {kind} OK bytes={size}")

    def test_physical_file_tracking_uses_opened_access_state(self):
        # SdFat O_RDWR (0x02) is not O_WRONLY / O_WRITE (0x01).
        # The ordinary ROM and SAVE creation helper opens O_RDWR | O_CREAT.
        # Never let the original mistaken bit test silently skip such files.
        root = Path(__file__).resolve().parents[1] / "Cart_Reader"
        storage = (root / "PcStorage.cpp").read_text(encoding="utf-8")
        tracker = (root / "ZZ_StandaloneAuto.ino").read_text(encoding="utf-8")
        self.assertIn("opened && local.isFile() && local.isWritable()", storage)
        self.assertIn("sdHostFileOpened(this, path);", storage)
        helper = tracker.split("void sdHostFileOpened(", 1)[1].split("bool sdHostFileActive(", 1)[0]
        self.assertNotIn("O_WRITE", helper)
        self.assertNotIn("uint8_t flags", helper)

    def test_real_result_not_progress_or_pc_messages(self):
        b = self.ready()
        b.on_line("[*******************]")
        b.on_line("[SD dump speed] ROM 4194304 B / 20.000 s / 204.8 KiB/s")
        b.on_line("[SAVED] SNES/ROM/X/1/X.sfc (4194304 bytes) SHA256=aa")
        b.on_line("[VERIFY] CRC32=12345678 DB=match")
        self.assertFalse(b.rom_saved)
        self.assertFalse(b.rom_verified)
        self.assertIsNone(b.on_press())
        self.assertFalse(b.active)

    def test_rom_save_happy_path(self):
        b = self.ready(expected=32768)
        self.sd_result(b, "ROM", 4194304)
        self.assertEqual(b.on_press(), " ")
        self.assertEqual(b.on_menu("SNES Cart Reader", [("0", "Read ROM"), ("1", "Read Save")]), "1")
        self.sd_result(b, "SAVE", 32768)
        b.on_press()
        self.assertFalse(b.active)
        self.assertTrue(b.reason.startswith("一括吸出し完了: ROM + SAVE"))

    def test_no_save_and_menu_return(self):
        for target in ("GBA", "SNES", "N64", "MD"):
            with self.subTest(target=target):
                b = self.ready(target, save=False)
                self.sd_result(b, "ROM", 4194304)
                self.assertIsNone(b.on_menu(b.READ_MENUS[target], []))
                self.assertTrue(b.reason.startswith("一括吸出し完了: ROM"))

    def test_bad_results_stop(self):
        for line in ("[SD result] ROM FAIL bytes=4194304",
                     "[SD result] ROM OK bytes=0",
                     "[SD result] SAVE OK bytes=4194304",
                     "[SD result] ROM OK bytes=bad",
                     "[Storage Mode] PC", "[+] Reset"):
            with self.subTest(line=line):
                b = self.ready()
                b.on_line(line)
                self.assertFalse(b.active)
                self.assertFalse(b.rom_verified)

    def test_n64_size_and_save_size(self):
        b = self.ready("N64")
        b.n64_rom_bytes = 8388608
        self.sd_result(b, "ROM", 4194304)
        self.assertFalse(b.active)
        b = self.ready(expected=32768)
        self.sd_result(b, "ROM", 4194304)
        b.on_press()
        b.on_menu("SNES Cart Reader", [("1", "Read Save")])
        self.sd_result(b, "SAVE", 1024)
        self.assertFalse(b.active)
        self.assertTrue(b.save_failure_after_rom)

    def test_ok_without_matching_measurement_is_rejected(self):
        b = self.ready()
        b.on_line("[SD result] ROM OK bytes=4194304")
        self.assertFalse(b.active)
        b = self.ready()
        b.on_line("[SD measure] ROM")
        b.on_line("[SD transfer]\tROM\t4194304\t1000000\t500000")
        b.on_line("[SD result] ROM OK bytes=1234")
        self.assertFalse(b.active)

    def test_pc_mode_does_not_accept_sd_result(self):
        b = self.ready(storage="PC")
        self.sd_result(b, "ROM", 4194304)
        self.assertFalse(b.rom_verified)
        self.assertFalse(b.rom_saved)

    def test_all_known_targets_support_sd(self):
        for target in BatchDump.ROOT_NAMES:
            BatchDump().begin(target, "SD")
        with self.assertRaises(ValueError):
            BatchDump().begin("unsupported", "SD")

    def test_firmware_speed_and_invalid_records(self):
        s = format_sd_transfer("[SD transfer]\tROM\t8388608\t42500000\t20000000")
        self.assertIn("192.8 KiB/s", s)
        self.assertIn("SD write+close 20.000 s; read+other 22.500 s", s)
        for line in ("[SD transfer]\tROM\t0\t1000\t500",
                     "[SD transfer]\tROM\t512\t0\t0",
                     "[SD transfer]\tROM\t512\t100\t200",
                     "[SD transfer]\tROM\t512\t100"):
            self.assertIsNone(format_sd_transfer(line))

    def test_storage_fragmented_record_and_old_timer_suppressed(self):
        with tempfile.TemporaryDirectory() as root:
            logs = []
            st = Storage(root, log=logs.append)
            st.dispatch(1, b"")  # HELLO precedes console records on a real connection.
            for chunk in ("[Storage Mode] SD\r\n", "[+] Read ROM\r\n",
                          "[SD measure] ROM\r\n", "[", "*" * 19 + "]\r\n",
                          "[SD transfer]\tROM\t8388608\t425", "00000\t20000000\r\n"):
                st.dispatch(13, chunk.encode())
            speed = [x for x in logs if x.startswith("[SD dump speed]")]
            self.assertEqual(len(speed), 1)
            self.assertIn("192.8 KiB/s", speed[0])
            self.assertFalse(any(x.startswith("[SD dump time]") for x in logs))

    def test_manual_result_colours(self):
        result = DumpResult()
        result.feed("[+] Read ROM")
        result.feed("[SD result] ROM OK bytes=4096")
        self.assertEqual(result.state, "success")
        result.feed("[+] Read ROM")
        result.feed("[SD result] ROM FAIL bytes=4096")
        self.assertEqual(result.state, "failure")


if __name__ == "__main__":
    unittest.main()
