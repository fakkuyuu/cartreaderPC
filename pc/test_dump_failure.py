"""Exercise the same CRPC directory, open, stream, and close operations as the reader."""
import json
from pathlib import Path
import tempfile
import threading
import unittest
from unittest.mock import patch
import zlib

from storage import Storage


class DumpFailureTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name).resolve()
        self.logs = []
        self.store = Storage(self.root, self.logs.append, cancel_event=threading.Event())
        self.addCleanup(self.store.shutdown)
        self.op(1)

    def op(self, code, data=b""):
        packet = self.store.dispatch(code, data)
        self.assertEqual(packet[0], 0, self.logs)
        return packet[1:]

    def begin(self, title="GBA/ROM/T/246", filename="T.gba"):
        self.folder = self.root / title
        self.marked = self.root / (title + "_DUMPFAIL")
        self.op(6, b"/")
        self.op(7, title.encode())
        self.op(6, b"/" + title.encode())
        self.handle = self.op(2, b"\x07" + filename.encode())[:1]

    def write(self, data):
        self.op(22, self.handle + bytes(4) + data)

    def close(self):
        return self.op(3, self.handle)

    def test_verified_and_unknown_rom_stay_numeric(self):
        good = bytearray(512)
        good[0xbd] = 0xe7
        self.begin()
        self.write(good)
        self.assertEqual(self.close(), b"\x03")  # DB missing
        self.assertTrue((self.folder / "T.gba").exists())
        self.assertFalse(self.marked.exists())
        self.op(23)
        (self.root / "gba.txt").write_text(f"Known.gba\n{zlib.crc32(good):08X}\n\n")
        self.begin("GBA/ROM/T/247")
        self.write(good)
        self.assertEqual(self.close(), b"\x01")
        self.assertTrue((self.folder / "Known.gba").is_file())
        self.assertFalse(self.marked.exists())

    def test_bad_header_keeps_db_named_rom_companion_and_manifest(self):
        data = bytes(512)
        (self.root / "gba.txt").write_text(f"Known.gba\n{zlib.crc32(data):08X}\n\n")
        self.begin()
        self.write(data)
        self.assertEqual(self.close(), b"\x03")
        self.assertFalse(self.folder.exists())
        self.assertEqual((self.marked / "Known.gba").read_bytes(), data)
        self.assertTrue((self.marked / "Known.txt").is_file())
        self.assertEqual(self.store.last_rom_path, self.marked / "Known.gba")
        self.assertEqual(self.store.cwd, self.marked)
        contents = json.loads((self.root / ".pc-manifest.json").read_text(encoding="utf-8"))
        self.assertEqual(set(contents), {"GBA/ROM/T/246_DUMPFAIL/Known." + x for x in ("gba", "txt")})
        self.assertEqual(contents, self.store.manifest)

    def identify(self, db, key, title, field=1):
        handle = self.op(2, b"\x01/" + db.encode())[:1]
        self.op(21, handle + bytes([field]) + key + b"\0")
        self.op(3, handle)
        if title:
            self.op(13, title.encode() + b"\r\n")

    def nes_candidate(self, indexed=True, key=b"3F8AE1F8\0" + b"9E4FF8DC", title="Known.nes"):
        from indexed_text_db import build
        body = (b"Sibling.nes\r\n12345678,9E4FF8DC,HEADER\r\n\r\n"
                b"Known.nes\r\n62C67984,9E4FF8DC,HEADER\r\n\r\n")
        (self.root / "nes.txt").write_bytes(build("nes", body) if indexed else body)
        self.op(13, b"[+] NES/Famicom\r\nSearching database\r\n")
        self.identify("nes.txt", key, title)

    def read_nes(self, number, payload=b"bad", raw=False):
        self.op(13, b"[+] Read PRG/CHR\n" if raw else b"[+] Read iNES Rom\n")
        self.begin("NES/ROM/Known/" + str(number), "T.bin" if raw else "T.nes")
        self.write(payload if raw else b"NES\x1a" + bytes(12) + payload)
        return self.close()

    def test_selected_nes_failure_keeps_files_and_manifest(self):
        for i, indexed in enumerate((True, False)):
            self.op(6, b"/")
            self.nes_candidate(indexed)
            self.assertEqual(self.read_nes(17 + i), b"\x03")
            self.assertTrue(self.marked.is_dir())
            self.assertFalse(self.folder.exists())
            self.assertIn("expected=62C67984", (self.marked / "T.txt").read_text(encoding="utf-8"))
            self.assertTrue(self.store.last_verification.endswith(" DB=no match"))
            self.assertEqual(self.store.last_rom_path, self.marked / "T.nes")
            self.assertEqual(self.store.cwd, self.marked)
            saved = json.loads((self.root / ".pc-manifest.json").read_text(encoding="utf-8"))
            for ext in (".nes", ".txt"):
                self.assertIn((self.marked / ("T" + ext)).relative_to(self.root).as_posix(), saved)

    def test_nes_unknown_and_stale_selection(self):
        for i, (key, title, reset) in enumerate((
                (b"AABBCCDD", "Known.nes", b""),
                (b"9E4FF8DC", "Unlisted.nes", b""),
                (b"9E4FF8DC", "Known.nes", b"[+] Reset\n"),
                (b"9E4FF8DC", "Known.nes", b"[+] Change Mapper\n"),
                (b"9E4FF8DC", "Known.nes", b"[+] NES/Famicom\n"),
                (b"9E4FF8DC", "Known.nes", b"OSCR HW3 V15.5-PC136\n"))):
            self.nes_candidate(key=key, title=title)
            if reset:
                self.op(13, reset)
            self.assertEqual(self.read_nes(i), b"\x03")
            self.assertTrue(self.folder.is_dir())
            self.assertFalse(self.marked.exists())

    def test_removed_db_does_not_mean_bad_dump(self):
        self.nes_candidate()
        (self.root / "nes.txt").unlink()
        self.read_nes(17)
        self.assertTrue(self.folder.is_dir())

    def test_raw_nes_uses_nes_db_without_ines_header_or_rename(self):
        self.nes_candidate()
        self.assertEqual(self.read_nes(17, raw=True), b"\x03")
        self.assertEqual((self.marked / "T.bin").read_bytes(), b"bad")
        data = b"raw"
        (self.root / "nes.txt").write_text(f"Known.nes\n{zlib.crc32(data):08X},9E4FF8DC,HEADER\n\n")
        self.assertEqual(self.read_nes(18, data, raw=True), b"\x01")
        self.assertEqual((self.folder / "T.bin").read_bytes(), data)
        self.assertFalse((self.folder / "Known.nes").exists())

    def test_legacy_secondary_crc_is_not_a_full_match(self):
        payload = b"bad"
        key = f"{zlib.crc32(payload):08X}".encode()
        self.nes_candidate(indexed=False)
        db = self.root / "nes.txt"
        db.write_bytes(db.read_bytes().replace(b"9E4FF8DC", key))
        self.identify("nes.txt", key, "Known.nes")
        self.assertEqual(self.read_nes(7, payload), b"\x03")
        self.assertTrue(self.marked.is_dir())

    def test_nes_crc_hit_wins_over_initial_candidate(self):
        self.nes_candidate()
        data = b"another revision"
        (self.root / "nes.txt").write_text(
            f"Known.nes\n62C67984,9E4FF8DC,HEADER\n\nOther.nes\n{zlib.crc32(data):08X},9E4FF8DC,HEADER\n\n")
        self.assertEqual(self.read_nes(8, data), b"\x01")
        self.assertTrue((self.folder / "Other.nes").is_file())
        self.assertFalse(self.marked.exists())

    def test_other_known_cartridges_mismatch(self):
        cases = (
            ("GBA", "gba", 1, b"ABCD", "Game.gba", b"ABCD,04,SRAM"),
            ("N64", "z64", 1, b"ABCDEF01", "", b"ABCDEF01,08,0"),
            ("SNES", "sfc", 254, b"4321,01234567", "", b"4321,01234567,LO"),
        )
        for system, extension, field, key, title, fields in cases:
            self.op(13, b"[+] Game Cartridge\n")
            db = system.lower() + ".txt"
            (self.root / db).write_bytes(b"Game." + extension.encode() + b"\n12345678," + fields + b"\n\n")
            self.identify(db, key, title, field)
            self.op(13, b"[+] Read ROM\n")
            self.begin(system + "/ROM/G/1", "G." + extension)
            data = bytearray(512)
            data[0xbd] = 0xe7  # valid GBA header checksum
            self.write(data)
            self.assertEqual(self.close(), b"\x03")
            self.assertTrue(self.marked.is_dir(), system)
            self.assertIn("expected=12345678", self.store.last_verification)

    def test_ambiguous_db_key_not_marked(self):
        (self.root / "n64.txt").write_bytes(
            b"A.z64\n12345678,ABCDEF01,08,0\n\nB.z64\n65432100,ABCDEF01,08,0\n\n")
        self.identify("n64.txt", b"ABCDEF01", "")
        self.op(13, b"[+] Read ROM\n")
        self.begin("N64/ROM/Test/1", "Test.z64")
        self.write(bytes(512))
        self.assertEqual(self.close(), b"\x03")
        self.assertTrue(self.folder.is_dir())
        self.assertFalse(self.marked.exists())

    def test_snes_checksum_mismatch(self):
        self.begin("SNES/ROM/Test/12", "Test.sfc")
        for i in range(64):
            self.op(22, self.handle + (i * 512).to_bytes(4, "little") + bytes([1]) * 512)
        self.close()
        self.assertTrue((self.marked / "Test.sfc").exists())

    def test_pce_no_db_is_not_a_checksum_error(self):
        self.begin("PCE/ROM/T/1", "T.pce")
        self.write(bytes(512))
        self.assertEqual(self.close(), b"\x03")
        self.assertTrue((self.folder / "T.pce").exists())

    def test_disconnect_preserves_partial_save_and_manifest(self):
        self.begin("SNES/SAVE/T/0", "T.srm")
        self.write(b"test")
        self.assertTrue(self.store.shutdown())
        self.assertEqual((self.marked / "T.srm").read_bytes(), b"test")
        self.assertEqual(self.store.manifest["SNES/SAVE/T/0_DUMPFAIL/T.srm"]["state"], "incomplete")

    def test_2m_abort_and_new_attempt(self):
        self.begin("N64/ROM/T/0", "T.z64")
        self.store.commit_2m_window(self.handle[0], 0, bytes(512))
        self.store.shutdown()
        previous = self.marked / "T.z64"
        self.begin("N64/ROM/T/1", "T.z64")
        self.write(bytes(512))
        self.close()
        self.assertTrue(previous.is_file())
        self.assertTrue((self.folder / "T.z64").is_file())

    def test_fragmented_reader_status_after_close(self):
        self.begin("MD/ROM/T/2", "T.md")
        self.write(bytes(512))
        self.close()
        self.op(13, b"\n[DUMPFAIL]\tMD/ROM/T/1\n")
        self.assertTrue(self.folder.exists())
        self.op(13, b"\n[DUMPFA")
        self.op(13, b"IL]\tMD/ROM/T/2\r\n")
        self.op(13, b"\n[DUMPFAIL]\tMD/ROM/T/2\r\n")
        self.assertTrue((self.marked / "T.md").exists())
        self.assertFalse(self.folder.exists())

    def test_old_status_after_prompt_is_ignored(self):
        self.begin("MD/ROM/T/2", "T.md")
        self.write(b"ok")
        self.close()
        self.op(23)
        self.op(13, b"\n[DUMPFAIL]\tMD/ROM/T/2\n")
        self.assertTrue(self.folder.exists())

    def test_existing_target_never_replaced(self):
        self.begin()
        self.marked.mkdir()
        (self.marked / "original").write_bytes(b"old")
        self.write(b"bad")
        self.close()
        self.assertEqual((self.folder / "T.gba").read_bytes(), b"bad")
        self.assertEqual((self.marked / "original").read_bytes(), b"old")
        self.assertIn("cannot rename", "".join(self.logs))

    def test_existing_directory_not_owned(self):
        (self.root / "GBA/ROM/T/246").mkdir(parents=True)
        self.begin()
        self.write(b"bad")
        self.close()
        self.assertTrue(self.folder.is_dir())
        self.assertFalse(self.marked.exists())

    def test_unrelated_files_block_rename(self):
        self.begin()
        (self.folder / "other.sav").write_bytes(b"keep")
        self.store.shutdown()
        self.assertTrue((self.folder / "other.sav").is_file())

    def test_unnumbered_directory_ignored(self):
        self.begin("GB/ROM/T/other", "T.gb")
        self.store.shutdown()
        self.assertTrue(self.folder.is_dir())

    def test_zero_length_save(self):
        self.begin("GB/SAVE/T/246", "T.sav")
        self.close()
        self.assertTrue((self.marked / "T.sav").is_file())

    def test_existing_cancel_behaviour(self):
        self.begin("GB/SAVE/T/246", "T.sav")
        self.write(b"abc")
        self.store.cancel_event.set()
        self.op(25, self.handle + (3).to_bytes(4, "little"))
        self.close()
        self.assertFalse((self.folder / "T.sav").exists())
        self.assertFalse(self.marked.exists())

    def test_sync_failure_does_not_lose_data(self):
        self.begin()
        self.write(b"abc")
        with patch("storage.os.fsync", side_effect=OSError("disk error")):
            self.assertEqual(self.store.dispatch(3, self.handle), b"\x01")
            self.assertTrue(self.store.shutdown())
        self.assertEqual((self.marked / "T.gba").read_bytes(), b"abc")

    def test_verification_failure_after_close(self):
        self.begin()
        self.write(b"abc")
        with patch.object(self.store, "verify_rom", side_effect=OSError("I/O error")):
            self.assertEqual(self.store.dispatch(3, self.handle), b"\x01")
        self.store.shutdown()
        self.assertEqual((self.marked / "T.gba").read_bytes(), b"abc")


if __name__ == "__main__":
    unittest.main()
