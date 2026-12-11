"""Same indexed DB bytes for physical SD, PC protocol and GUI."""
import struct
import tempfile
import unittest
import zlib
from pathlib import Path
from indexed_text_db import DATABASES, build
from indexed_db_host import open_database_body, database_candidates, lookup_rom_title
from storage import Storage


class UnifiedHostDbTests(unittest.TestCase):
    def test_all_real_dbs_body_and_offsets(self):
        root = Path(__file__).resolve().parents[1] / "sd"
        with tempfile.TemporaryDirectory() as td:
            target = Path(td)
            store = Storage(target, log=lambda _: None)
            self.assertEqual(store.dispatch(1, b"")[0], 0)
            for kind in DATABASES:
                name = kind + ".txt"
                raw = (root / name).read_bytes()
                data = build(kind, raw)
                db = target / name
                db.write_bytes(data)
                counts = data[:64].split(b",")[1:3]
                start = 64 + 32 * sum(int(c, 16) for c in counts)
                body = data[start:]
                opened = store.dispatch(2, b"\1" + name.encode())
                self.assertEqual(opened[0], 0, name)
                h, flags, size = struct.unpack("<BBI", opened[1:])
                self.assertEqual((flags, size), (0, len(body)), name)
                first, meta, _ = body.split(b"\r\n", 2)
                key = meta.split(b",")[0]
                result = store.dispatch(21, bytes((h, 0)) + key + b"\0")
                self.assertEqual(result, b"\0" + struct.pack("<I", 0), name)
                self.assertEqual(store.dispatch(4, bytes((h,)) + struct.pack("<IH", 0, 32)),
                                 b"\0" + body[:32], name)
                self.assertEqual(store.dispatch(3, bytes((h,))), b"\0\0")
                title = first.decode("utf-8", errors="replace")
                letter = title[:1].upper()
                if letter not in "ABCDEFGHIJKLMNOPQRSTUVWXYZ":
                    letter = "#"
                self.assertIn((title, 0), database_candidates(db, letter), name)
                self.assertEqual(lookup_rom_title(db, key.decode()), title.strip(), name)
                self.assertEqual(db.read_bytes(), data, name)
                stream, n, indexed = open_database_body(db)
                with stream:
                    self.assertTrue(indexed)
                    self.assertEqual(n, len(body))
                    self.assertEqual(stream.read(), body)

    def test_multi_key_duplicate_selection_and_body_offsets(self):
        raw = (b"Alpha.nes\r\n12345678,11111111,HEADER\r\n\r\n"
               b"Beta.nes\r\n12345679,22222222,HEADER\r\n\r\n"
               b"Bravo.nes\r\n1234567A,22222222,HEADER\r\n\r\n")
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            path = root / "nes.txt"
            path.write_bytes(build("nes", raw))
            beta = raw.index(b"Beta.nes")
            store = Storage(root, log=lambda _: None)
            store.dispatch(1, b"")
            h = store.dispatch(2, b"\1nes.txt")[1]
            self.assertEqual(store.dispatch(21, bytes((h, 1)) + b"22222222\0"),
                             b"\0" + struct.pack("<I", beta))
            self.assertEqual(store.dispatch(21, bytes((h, 1)) + b"22222222\0" + b"11111111\0"),
                             b"\0" + struct.pack("<I", 0))
            self.assertEqual(store.dispatch(4, bytes((h,)) + struct.pack("<IH", beta, 8)), b"\0Beta.nes")
            self.assertEqual(store.dispatch(3, bytes((h,))), b"\0\0")
            self.assertIn(("Beta.nes", beta), database_candidates(path, "B"))

    def test_verify_and_rename_with_same_indexed_file(self):
        payload = b"indexed ROM verification" * 100
        key = f"{zlib.crc32(payload):08X}"
        with tempfile.TemporaryDirectory() as td:
            # Match the resolved virtual-SD root (Windows may use an 8.3 alias).
            root = Path(td).resolve()
            db = root / "pce.txt"
            db.write_bytes(build("pce", f"Correct.pce\n{key}\n\n".encode()))
            path = root / "original.pce"
            path.write_bytes(payload)
            storage = Storage(root, log=lambda _: None)
            storage.manifest[path.name] = {"state": "closed"}
            self.assertEqual(storage.verify_rom(path), 1)
            self.assertEqual((root / "Correct.pce").read_bytes(), payload)
            self.assertIn("DB=Correct.pce", storage.last_verification)
            self.assertTrue(db.read_bytes().startswith(b"OSCRIDX1"))

    def test_plain_manual_lists_and_bad_index(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for name in ("msxcart.txt", "gb.txt"):
                path = root / name
                raw = b"Alpha\n12345678\n\n"
                path.write_bytes(raw)
                f, size, indexed = open_database_body(path)
                with f:
                    self.assertFalse(indexed)
                    self.assertEqual((size, f.read()), (len(raw), raw))
            path = root / "gb.txt"
            path.write_bytes(build("gb", b"Alpha.gb\n12345678\n")[:-1])
            with self.assertRaises(ValueError):
                open_database_body(path)
            store = Storage(root, log=lambda _: None)
            store.dispatch(1, b"")
            self.assertEqual(store.dispatch(2, b"\1gb.txt"), b"\1")
            self.assertFalse(store.handles)


if __name__ == "__main__":
    unittest.main()
