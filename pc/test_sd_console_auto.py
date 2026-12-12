"""Tests for exact console evidence used by the extended SD Auto paths."""
import unittest
from sd_console_auto import SdConsoleEvidence


class SdConsoleEvidenceTests(unittest.TestCase):
    def rom(self, target):
        e = SdConsoleEvidence(target)
        e.start("ROM")
        if e.system == "PCE":
            self.assertIsNone(e.feed("Detected size: 512KB"))
        self.assertIsNone(e.feed(f"Saving to {e.system}/ROM/Game/42/..."))
        return e

    def test_rom_database_match_split_and_joined(self):
        for target, ext in (("NES", ".nes"), ("PCE_SWAP", ".pce"),
                            ("PCE_RAW", ".pce"), ("WS", ".wsc")):
            for joined in (False, True):
                with self.subTest(target=target, joined=joined):
                    e = self.rom(target)
                    db = f"[PC DB] {e.system.lower()}.txt: found"
                    self.assertIsNone(e.feed("CRC32... 12345678" + (db if joined else "")))
                    if not joined:
                        self.assertIsNone(e.feed(db))
                    self.assertFalse(e.rom_verified)
                    self.assertIsNone(e.feed(" -> Trial and Error (Japan)" + ext))
                    self.assertTrue(e.rom_verified)

    def test_rom_crc_without_db_completion_never_approved(self):
        e = self.rom("NES")
        e.feed("[VERIFY] CRC32=12345678 DB=Example.nes")
        e.feed("[SAVED] NES/ROM/Game/42/Example.nes (32784 bytes) SHA256=abcd")
        e.feed("CRC32... 12345678")
        self.assertFalse(e.rom_verified)
        self.assertIsNotNone(e.feed("[PC DB] nes.txt: not found"))

    def test_wrong_database_and_invalid_path(self):
        e = self.rom("PCE_RAW")
        self.assertIsNotNone(e.feed("CRC32... 12345678[PC DB] gb.txt: found"))
        for path in ("Saving to NES/ROM/../42/...", "Saving to GB/ROM/Game/42/...",
                     "Saving to NES/SAVE/Game/42/...", "Saving to NES/ROM/Game/...",
                     "Saving to NES/ROM/Game/42/...extra"):
            e = SdConsoleEvidence("NES")
            e.start("ROM")
            self.assertIsNotNone(e.feed(path))
            self.assertFalse(e.rom_verified)

    def test_nes_needs_all_geometry(self):
        e = SdConsoleEvidence("NES")
        for line in ("MAPPER:   4", "PRG SIZE: 128K", "CHR SIZE: 0K", "RAM SIZE: 8K"):
            self.assertFalse(e.nes_ready)
            e.feed_nes_settings(line)
        self.assertTrue(e.nes_ready)
        self.assertEqual(e.nes_settings["RAM SIZE"], 8192)
        e.feed_nes_settings("PRG SIZE: 0K")
        self.assertFalse(e.nes_ready)

    def test_legacy_save_end_and_listing(self):
        for target, size, ending, suffix in (
                ("GB", 8192, ("Saved to GB/SAVE/Game/43/",), ".sav"),
                ("GB", 512, ("Saving to GB/SAVE/Game/43/...", "Done"), ".sav"),
                ("GB", 0x108000, ("Saving to GB/SAVE/Game/43/...", "OK"), ".sav"),
                ("NES", 8192, ("Saving to NES/SAVE/Game/43/...", "RAM FILE DUMPED!", "CRC: 12345678"), ".sav"),
                ("WS", 1024, ("Saving to WS/SAVE/Game/43/...", "Done"), ".eep"),
                ("WS", 8192, ("Saving to WS/SAVE/Game/43/...", "Done"), ".save")):
            with self.subTest(target=target, suffix=suffix, size=size):
                e = SdConsoleEvidence(target)
                e.start("SAVE")
                for line in ending:
                    self.assertIsNone(e.feed(line, size))
                self.assertTrue(e.save_end)
                self.assertFalse(e.list_verified)
                path = e.request_list(size)
                self.assertEqual(path, f"/{target}/SAVE/Game/43")
                self.assertIsNone(e.feed_list(f"[SD Browser] list begin\t{path}"))
                self.assertIsNone(e.feed_list("[SD Entry]\tF\tmetadata.txt\t50"))
                self.assertIsNone(e.feed_list(f"[SD Entry]\tF\tGame{suffix}\t{size}"))
                self.assertIsNone(e.feed_list(f"[SD Browser] list complete\t{path}"))
                self.assertTrue(e.list_verified)

    def test_save_stops_on_missing_or_malformed_evidence(self):
        e = SdConsoleEvidence("NES")
        e.start("SAVE")
        self.assertIsNotNone(e.feed("CRC: 12345678"))
        self.assertIsNone(e.request_list(8192))
        for sizes in ((), (0,), (4096,), (8192, 8192)):
            e.start("SAVE")
            for line in ("Saving to NES/SAVE/Game/43/...", "RAM FILE DUMPED!", "CRC: 12345678"):
                e.feed(line)
            path = e.request_list(8192)
            e.feed_list(f"[SD Browser] list begin\t{path}")
            for i, size in enumerate(sizes):
                e.feed_list(f"[SD Entry]\tF\tGame{i}.sav\t{size}")
            self.assertIsNotNone(e.feed_list(f"[SD Browser] list complete\t{path}"))
            self.assertFalse(e.list_verified)

    def test_pce_requires_auto_detected_size(self):
        e = SdConsoleEvidence("PCE_SWAP")
        e.start("ROM")
        self.assertIsNotNone(e.feed("Forced size: 512KB"))
        self.assertIsNotNone(e.feed("Detected size: 0KB"))
        e.feed("Saving to PCE/ROM/Game/42/...")
        self.assertIsNotNone(e.feed("CRC32... 12345678 -> Game.pce"))
        self.assertFalse(e.rom_verified)

    def test_verbose_readback_profile(self):
        e = self.rom("NES")
        self.assertIsNone(e.feed("CRC32... [SD CRC32 profile] bytes=131072 complete=1 restored=1 rx=FUSED"))
        self.assertIsNone(e.feed("[SD CRC32 alignment] status=1"))
        self.assertIsNone(e.feed("12345678[PC DB] nes.txt: found"))
        self.assertIsNone(e.feed(" -> Game.nes"))
        self.assertTrue(e.rom_verified)
        e = self.rom("NES")
        self.assertIsNotNone(e.feed("CRC32... [SD CRC32 profile] bytes=0 complete=0 restored=1 rx=FUSED"))

    def test_explicit_errors_not_db_titles(self):
        for line in ("Invalid Checksum", "GAMEPAK ERROR", "Database missing",
                     "Can't create file", "RAM SIZE 0K", "Checksum: AABB != CCDD"):
            self.assertIsNotNone(SdConsoleEvidence.stop_reason(line))
        self.assertIsNone(SdConsoleEvidence.stop_reason(" -> Trial and Error.nes"))


if __name__ == "__main__":
    unittest.main()
