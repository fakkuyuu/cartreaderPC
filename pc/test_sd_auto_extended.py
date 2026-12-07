"""Exercise the same BatchDump menu driver in PC and physical SD modes."""
import unittest
from batch_dump import BatchDump
from power_on_dump import PowerOnDump

READ = (("0", "Read ROM"), ("1", "Read Save"), ("2", "Write Save"), ("3", "Reset"))
NES = (("0", "Read iNES Rom"), ("1", "Read PRG/CHR"),
       ("2", "Read Save"), ("3", "Write Save"), ("4", "Set Mapper"),
       ("5", "Write Flash"), ("6", "Reset"))
GB_CHOICES = (("0", "Game Boy (Color)"), ("1", "GB Advance (3V)"))
PCE_CHOICES = (("0", "HuCARD(swapped)"), ("1", "HuCARD(not swapped)"),
               ("3", "Flash Repro HuCARD"))
PCE = (("0", "Read ROM"), ("1", "Read RAM Bank 1"), ("2", "Write RAM Bank 1"),
       ("6", "Reset"))


class ExtendedSdAutoTests(unittest.TestCase):
    def feed(self, batch, *lines):
        for line in lines:
            batch.on_line(line)

    def nes(self, ram="8K"):
        b = BatchDump()
        b.begin("NES", "SD")
        self.feed(b, "Searching database", "for 12345678...",
                  "[PC DB] nes.txt: found", "Select your cartridge", "Example.nes",
                  "MAPPER:   4", "PRG SIZE: 128K", "CHR SIZE: 0K", "RAM SIZE: " + ram)
        self.assertEqual(b.on_candidate(), " ")
        self.assertEqual(b.on_press(), " ")
        self.assertEqual(b.on_menu("NES CART READER", NES), "0")
        return b

    def rom(self, b, ext, system=None):
        system = system or b.target
        self.feed(b, f"Saving to {system}/ROM/Game/42/...",
                  f"CRC32... 12345678[PC DB] {system.lower()}.txt: found",
                  f" -> Game{ext}")
        self.assertTrue(b.rom_verified)

    def structured(self, b, kind="ROM", size=1048576):
        self.feed(b, f"[SD measure] {kind}",
                  f"[SD transfer]\t{kind}\t{size}\t1000000\t800000",
                  f"[SD result] {kind} OK bytes={size}")

    def check_save(self, b, menu, lines, suffix, size):
        self.feed(b, *lines)
        self.assertFalse(b.save_saved)
        self.assertEqual(b.on_press(), " ")
        self.assertIsNone(b.on_menu(b.READ_MENUS[b.target], menu))
        self.assertEqual(b.phase, "sd_save_check")
        path = b.sd_save_check_path()
        self.assertEqual(path, f"/{b.target}/SAVE/Game/43")
        self.assertIsNone(b.sd_save_check_path())
        self.feed(b, f"[SD Browser] list begin\t{path}", "[SD Entry]\tF\tGame.txt\t123",
                  f"[SD Entry]\tF\tGame{suffix}\t{size}", f"[SD Browser] list complete\t{path}")
        self.assertFalse(b.active)
        self.assertTrue(b.save_saved)

    def test_nes_rom_then_save_and_no_save(self):
        b = self.nes()
        self.rom(b, ".nes")
        self.assertEqual(b.on_press(), " ")
        self.assertEqual(b.on_menu("NES CART READER", NES), "2")
        self.check_save(b, NES, ("Saving to NES/SAVE/Game/43/...",
                                 "RAM FILE DUMPED!", "CRC: 01234567"), ".sav", 8192)
        b = self.nes("0K")
        self.rom(b, ".nes")
        self.assertIsNone(b.on_press())
        self.assertFalse(b.active)
        self.assertTrue(b.rom_verified)
        self.assertFalse(b.save_saved)

    def test_nes_manual_fallback_never_sends_key(self):
        for line in ("No data found.", "CRC not found in database",
                     "Using manual selection", "Set Mapper manually",
                     "Mapper not supported", "[LED]\tred"):
            with self.subTest(line=line):
                b = BatchDump()
                b.begin("NES", "SD")
                self.feed(b, "Searching database", line)
                self.assertFalse(b.active)
                self.assertIsNone(b.on_candidate())
                self.assertIsNone(b.on_menu("NES CART READER", NES))
                self.assertIsNone(b.on_press())

    def test_nes_candidate_requires_geometry_and_confirmation(self):
        b = BatchDump()
        b.begin("NES", "SD")
        self.feed(b, "Searching database", "Select your cartridge",
                  "MAPPER:   4", "PRG SIZE: 128K", "RAM SIZE: 8K")
        self.assertIsNone(b.on_candidate())
        self.assertFalse(b.active)
        b = BatchDump()
        b.begin("NES", "SD")
        self.assertIsNone(b.on_menu("NES CART READER", NES))
        self.assertFalse(b.active)

    def test_nes_initial_crc_is_not_full_rom_result(self):
        for lines in ((), ("[SAVED] NES/ROM/Game/42/Game.nes (131088 bytes) SHA256=abcd",
                           "[VERIFY] CRC32=12345678 DB=Game.nes"),
                      ("Saving to NES/ROM/Game/42/...", "CRC32... 12345678[PC DB] nes.txt: found"),
                      ("Saving to NES/ROM/Game/42/...", "CRC32... 12345678", " -> Not found"),
                      ("Saving to NES/ROM/Game/42/...", "CRC32... 12345678[PC DB] nes.txt: not found")):
            with self.subTest(lines=lines):
                b = self.nes()
                self.feed(b, *lines)
                self.assertIsNone(b.on_press())
                self.assertFalse(b.active)
                self.assertFalse(b.rom_verified)

    def test_nes_save_requires_crc_reread(self):
        b = self.nes()
        self.rom(b, ".nes")
        b.on_press()
        b.on_menu("NES CART READER", NES)
        self.feed(b, "Saving to NES/SAVE/Game/43/...", "RAM FILE DUMPED!")
        self.assertIsNone(b.on_press())
        self.assertFalse(b.active)
        self.assertTrue(b.save_failure_after_rom)

    def test_gb_uses_structured_rom_and_legacy_save_formats(self):
        for info, size, ending in (
                ("8 KB", 8192, ("Saved to GB/SAVE/Game/43/",)),
                ("512 Byte", 512, ("Saving to GB/SAVE/Game/43/...", "Done")),
                ("1.03 MB", 0x108000, ("Saving to GB/SAVE/Game/43/...", "OK"))):
            with self.subTest(info=info):
                b = BatchDump()
                b.begin("GB", "SD")
                self.assertEqual(b.on_menu("Select Game Boy", GB_CHOICES), "0")
                b.on_line("Save Size: " + info)
                self.assertEqual(b.on_press(), " ")
                self.assertEqual(b.on_menu("GB Cart Reader", READ), "0")
                self.structured(b)
                self.assertEqual(b.on_press(), " ")
                self.assertEqual(b.on_menu("GB Cart Reader", READ), "1")
                self.check_save(b, READ, ending, ".sav", size)

    def test_gb_missing_structured_result_cannot_use_crc_text(self):
        b = BatchDump()
        b.begin("GB", "SD")
        b.on_menu("Select Game Boy", GB_CHOICES)
        b.on_line("Save Size: None")
        b.on_menu("GB Cart Reader", READ)
        self.feed(b, "Saving to GB/ROM/Game/42/...", "Checksum: F0C5 -> OK",
                  "CRC32... 59BEB372[PC DB] gb.txt: found", " -> Game.gbc")
        self.assertIsNone(b.on_press())
        self.assertFalse(b.rom_verified)

    def test_pce_variants_read_rom_only(self):
        for target, choice in (("PCE_SWAP", "0"), ("PCE_RAW", "1")):
            b = BatchDump()
            b.begin(target, "SD")
            self.assertEqual(b.on_menu("Select device", PCE_CHOICES), choice)
            self.assertEqual(b.on_menu("PCE HuCARD menu", PCE), "0")
            b.on_line("Detected size: 512KB")
            self.rom(b, ".pce", "PCE")
            self.assertIsNone(b.on_press())
            self.assertFalse(b.active)
            self.assertFalse(b.save_saved)

    def test_pce_forced_size_stops(self):
        b = BatchDump()
        b.begin("PCE_RAW", "SD")
        b.on_menu("Select device", PCE_CHOICES)
        b.on_menu("PCE HuCARD menu", PCE)
        b.on_line("Forced size: 512KB")
        self.assertFalse(b.active)
        self.assertIsNone(b.on_press())

    def test_ws_requires_checksum_and_db_then_save(self):
        b = BatchDump()
        b.begin("WS", "SD")
        b.on_line("Save: Eeprom 8 Kb")
        self.assertEqual(b.on_press(), " ")
        self.assertEqual(b.on_menu("WS Menu", READ), "0")
        self.feed(b, "Saving to WS/ROM/Game/42/...", "Result: 1234(1234) matches.",
                  "CRC32... 12345678[PC DB] ws.txt: found", " -> Game.wsc")
        self.assertEqual(b.on_press(), " ")
        self.assertEqual(b.on_menu("WS Menu", READ), "1")
        self.check_save(b, READ, ("Saving to WS/SAVE/Game/43/...", "Done"), ".eep", 1024)

    def test_ws_missing_checksum_and_header_error_stop(self):
        b = BatchDump()
        b.begin("WS", "SD")
        b.on_line("Cartridge Error: WS header unreadable")
        self.assertFalse(b.active)
        b = BatchDump()
        b.begin("WS", "SD")
        b.on_line("Save: None")
        b.on_menu("WS Menu", READ)
        self.rom(b, ".ws")
        self.assertIsNone(b.on_press())
        self.assertFalse(b.active)
        self.assertFalse(b.ws_checksum_matches)

    def test_save_list_failures_never_approve(self):
        for kind in ("wrong-path", "wrong-size", "duplicate", "missing", "failed", "disconnect"):
            with self.subTest(kind=kind):
                b = self.nes()
                self.rom(b, ".nes")
                b.on_press()
                b.on_menu("NES CART READER", NES)
                self.feed(b, "Saving to NES/SAVE/Game/43/...", "RAM FILE DUMPED!", "CRC: 12345678")
                self.assertEqual(b.on_press(), " ")
                b.on_menu("NES CART READER", NES)
                path = b.sd_save_check_path()
                if kind == "wrong-path":
                    b.on_line("[SD Browser] list begin\t/NES/SAVE/Other/43")
                elif kind == "failed":
                    b.on_line("[SD Browser] request failed")
                elif kind == "disconnect":
                    b.on_line("[Disconnected]")
                elif kind == "missing":
                    b.on_line("[Reader] input ready")
                else:
                    self.feed(b, f"[SD Browser] list begin\t{path}",
                              f"[SD Entry]\tF\tGame.sav\t{4096 if kind == 'wrong-size' else 8192}")
                    if kind == "duplicate":
                        b.on_line("[SD Entry]\tF\tOther.sav\t8192")
                    b.on_line(f"[SD Browser] list complete\t{path}")
                self.assertFalse(b.active)
                self.assertFalse(b.save_saved)
                self.assertTrue(b.rom_verified)
                self.assertIsNone(b.on_press())

    def test_structured_record_cannot_fall_back_to_legacy(self):
        b = self.nes("0K")
        self.feed(b, "[SD measure] ROM", "Saving to NES/ROM/Game/42/...",
                  "CRC32... 12345678", " -> Game.nes")
        self.assertIsNone(b.on_press())
        self.assertFalse(b.rom_verified)

    def test_existing_sd_modes_keep_strict_completion(self):
        for target in ("GBA", "SNES", "N64", "MD"):
            b = BatchDump()
            b.begin(target, "SD")
            b.phase = "rom_read"
            b.save = False
            self.feed(b, "[SAVED] GBA/ROM/Game/42/Game.gba (1048576 bytes) SHA256=abcd",
                      "[VERIFY] CRC32=12345678 DB=Game.gba")
            self.assertFalse(b.rom_verified)
            self.structured(b)
            self.assertTrue(b.rom_verified)
            self.assertIsNone(b.on_press())
            self.assertFalse(b.active)


if __name__ == "__main__":
    unittest.main()
