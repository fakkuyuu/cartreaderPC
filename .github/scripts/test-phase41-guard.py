#!/usr/bin/env python3
"""Regression checks for complete AVR function extraction and relocation."""
import importlib.util
import struct
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("phase41_check", Path(__file__).with_name("phase41-check.py"))
guard = importlib.util.module_from_spec(spec)
spec.loader.exec_module(guard)


def fixture(directory, base=0x100, subtract=1, omit_zero=False, omit_nonzero=False):
    directory.mkdir(parents=True, exist_ok=True)
    code = bytes((0x12, 0xe0, 0, 0, 0x10 | subtract, 0x50, 0xe9, 0xf7))
    names = b"\0.text\0.shstrtab\0"
    section_offset = 52 + len(code) + len(names)
    header = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01" + bytes(9), 2, 83, 1, base, 0, section_offset, 0, 52, 0, 0, 40, 3, 2)
    sections = bytes(40) + struct.pack("<10I", 1, 1, 6, base, 52, len(code), 0, 0, 2, 0) + struct.pack("<10I", 7, 3, 0, 0, 60, len(names), 0, 0, 1, 0)
    (directory / "firmware.elf").write_bytes(header + code + names + sections)
    (directory / "avr-nm.txt").write_text(f"{base:08x} 00000008 T gbSdFastCrcSend512\n")
    lines = [f"{base:08x} <gbSdFastCrcSend512>:", f" {base:x}: 12 e0 ldi r17, 0x02", f"{base+2:08x} <.LBB987>:"]
    if not omit_zero:
        lines.append(f" {base+2:x}: 00 00 nop")
    if not omit_nonzero:
        lines.append(f" {base+4:x}: {0x10 | subtract:02x} 50 subi r17, 0x0{subtract}")
    lines.append(f" {base+6:x}: e9 f7 brne .-6 ; 0x{base+2:x} <.LBB987>")
    (directory / "avr-objdump.txt").write_text("\n".join(lines) + "\n")
    return directory / "avr-objdump.txt"


class GuardExtraction(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)

    def tearDown(self):
        self.temp.cleanup()

    def code(self, path):
        return guard.disassembly(path)["gbSdFastCrcSend512"]

    def test_local_label_does_not_truncate_hot_loop(self):
        code = self.code(fixture(self.root / "one"))
        self.assertEqual(len(code), 4)
        self.assertIn("subi r17, 0x01", code)

    def test_address_relocation_only_is_equal(self):
        self.assertEqual(self.code(fixture(self.root / "one", 0x100)), self.code(fixture(self.root / "two", 0x300)))

    def test_changed_loop_immediate_remains_visible(self):
        self.assertNotEqual(self.code(fixture(self.root / "one")), self.code(fixture(self.root / "two", subtract=2)))

    def test_suppressed_nop_is_restored_from_elf(self):
        self.assertEqual(self.code(fixture(self.root / "one")), self.code(fixture(self.root / "two", omit_zero=True)))

    def test_nonzero_disassembly_gap_is_rejected(self):
        with self.assertRaisesRegex(ValueError, "Incomplete disassembly"):
            self.code(fixture(self.root / "one", omit_nonzero=True))

    def test_raw_disassembly_bytes_must_match_elf(self):
        path = fixture(self.root / "one")
        path.write_text(path.read_text().replace("12 e0", "13 e0"))
        with self.assertRaisesRegex(ValueError, "differ from the ELF"):
            self.code(path)


if __name__ == "__main__":
    unittest.main()
