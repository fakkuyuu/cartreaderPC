"""Exhaustive parity and packaging checks for the actual shipped text DBs."""
import collections
from pathlib import Path
import tempfile
import unittest
import indexed_text_db as db

ROOT = Path(__file__).resolve().parents[1]

def parse_independent(raw):
    # Independent reference for the original name/data/blank record order.
    lines = raw.replace(b"\r\n", b"\n").split(b"\n")
    while lines and not lines[-1]:
        lines.pop()
    assert len(lines) % 3 == 2
    return [(lines[i], lines[i+1]) for i in range(0, len(lines), 3)]

def reference(kind, records):
    primary, secondary = collections.defaultdict(list), collections.defaultdict(list)
    body = bytearray()
    for title, metadata in records:
        pos = len(body)
        fields = metadata.split(b",")
        primary[fields[0]].append(pos)
        if kind in ("nes", "gba", "n64"):
            secondary[fields[1]].append(pos)
        elif kind == "snes":
            secondary[fields[1] + fields[2]].append(pos)
        body.extend(title + b"\r\n" + metadata + b"\r\n\r\n")
    return primary, secondary, bytes(body)

def unpack_rows(data, count, start):
    index = {}
    previous = None
    for i in range(count):
        row = data[start+32*i:start+32*(i+1)]
        assert len(row) == 32 and row[12:13] == row[21:22] == b","
        assert row[23:] == b" "*7 + b"\r\n"
        key = row[:12]
        assert previous is None or previous < key
        previous = key
        index[key.rstrip(b" ")] = (int(row[13:21], 16), row[22:23] == b"1")
    return index

class IndexedDbTest(unittest.TestCase):
    def test_all_real_databases(self):
        total = 0
        for kind in db.DATABASES:
            raw = (ROOT / "sd" / (kind+".txt")).read_bytes()
            p, s, expected = reference(kind, parse_independent(raw))
            data = db.build(kind, raw)
            fields = data[:64].strip().split(b",")
            self.assertEqual(fields[0], db.MAGIC)
            n0,n1,size,last = (int(x, 16) for x in fields[1:])
            start = 64+32*(n0+n1)
            self.assertEqual(data[start:], expected)
            self.assertEqual(size, len(expected))
            self.assertEqual(expected[last:].count(b"\r\n"), 3)
            for actual, ref in ((unpack_rows(data,n0,64),p),
                                (unpack_rows(data,n1,64+32*n0),s)):
                self.assertEqual(actual, {key:(positions[0],len(positions)==1)
                                          for key,positions in ref.items()})
                total += len(ref)
            self.assertEqual(db.build(kind,data), data)
            self.assertEqual(db.build(kind,data.replace(b"\r\n",b"\n")),data)
            print(f"{kind}: {len(p)} full CRC, {len(s)} initial keys, "
                  f"{len(expected)} -> {len(data)} bytes")
        print(f"Verified {total} unique index keys against original records")

    def test_edit_and_errors(self):
        raw = b"A.nes\r\n12345678,11111111,HEADER\r\n\r\nB.nes\r\n12345679,11111111,HEADER\r\n\r\n"
        a = db.build("nes", raw)
        b = db.build("nes", a.replace(b"A.nes", b"A much longer.nes"))
        self.assertIn(b"A much longer.nes\r\n", b)
        self.assertEqual(db.build("nes",b), b)
        for malformed in (b"", b"bad\nnot-crc\n\n", b"A\n12345678,INVALID\n"):
            with self.assertRaises((ValueError,IndexError)):
                db.build("nes", malformed)
        with tempfile.TemporaryDirectory() as td:
            with self.assertRaises(ValueError):
                db.convert(td,td)

if __name__ == "__main__":
    unittest.main()
