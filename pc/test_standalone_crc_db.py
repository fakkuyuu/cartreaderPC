"""Regression for the shared CRC32 table and existing DB lookup operation."""
import re
import random
import struct
import tempfile
import unittest
import zlib
from pathlib import Path

from storage import Storage

ROOT = Path(__file__).resolve().parents[1]


class StandaloneCrcDbTests(unittest.TestCase):
    def test_full_byte_table_matches_standard_crc32(self):
        source = (ROOT / "Cart_Reader/PcStorage.cpp").read_text(encoding="utf-8")
        raw = source.split("gbaRepairCrc32Table[256] PROGMEM = {", 1)[1].split("};", 1)[0]
        table = [int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]+)UL", raw)]
        self.assertEqual(len(table), 256)
        rng = random.Random(1234)
        for size in (0, 1, 7, 8, 9, 255, 256, 511, 512, 513, 1024, 4097, 65536):
            data = bytes(rng.randrange(256) for _ in range(size))
            crc = 0xffffffff
            for b in data:
                crc = (crc >> 8) ^ table[(crc ^ b) & 255]
            self.assertEqual(crc ^ 0xffffffff, zlib.crc32(data))

    def test_existing_host_record_search_first_match_and_missing(self):
        records = (
            b"first.z64\r\n00000000,11111111,08,0\r\n\r\n",
            b"wanted.z64\r\n12345678,ABCDEF12,08,0\r\n\r\n",
            b"duplicate.z64\r\n12345678,ABCDEF12,16,0\r\n\r\n",
        )
        with tempfile.TemporaryDirectory() as root:
            file = Path(root) / "n64.txt"
            file.write_bytes(b"".join(records))
            store = Storage(root, log=lambda _: None)
            self.assertEqual(store.dispatch(1, b"")[0], 0)
            handle = store.allocate(file, 1)[0]
            try:
                for field, key, want in (
                    (0, b"12345678", len(records[0])),
                    (1, b"ABCDEF12", len(records[0])),
                    (0, b"ABCDEF12", 0xffffffff),
                    (1, b"12345678", 0xffffffff),
                    (0, b"DEADBEEF", 0xffffffff),
                ):
                    with self.subTest(field=field, key=key):
                        result = store.dispatch(21, bytes((handle, field)) + key + b"\0")
                        self.assertEqual(result, b"\0" + struct.pack("<I", want))
            finally:
                store.close_handle(handle)

    def test_crc_db_hooks_and_ram_fallback(self):
        source = (ROOT / "Cart_Reader/Cart_Reader.ino").read_text(encoding="utf-8")
        n64 = (ROOT / "Cart_Reader/N64.ino").read_text(encoding="utf-8")
        self.assertIn("seekDbRecordFast(myFile, 0, crcStr);", source)
        self.assertIn("seekDbRecordFast(myFile, 1, checksumStr);", n64)
        self.assertIn("crc32TableByte<false>", source)
        self.assertIn("return sdCrc32RamUpdate(buffer, length, crc, ramTable);", source)
        self.assertIn("readRomBlockR38_N64<false>", n64)
        self.assertIn("readRomBlockR38_N64<true>", n64)


if __name__ == "__main__":
    unittest.main()
