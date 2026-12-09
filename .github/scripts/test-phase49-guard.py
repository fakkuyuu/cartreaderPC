#!/usr/bin/env python3
"""Regression checks for complete AVR function extraction and relocation."""
import importlib.util
import struct
import tempfile
import unittest
from pathlib import Path

spec = importlib.util.spec_from_file_location("phase49_check", Path(__file__).with_name("phase49-check.py"))
guard = importlib.util.module_from_spec(spec)
spec.loader.exec_module(guard)


def write_elf(directory, base, code, symbol_specs, data_objects=()):
    names = b"\0.text\0.shstrtab\0.strtab\0.symtab\0.bss\0"
    strings = b"\0"
    symbols = bytes(16)
    for name, address, size, kind in symbol_specs:
        symbols += struct.pack("<IIIBBH", len(strings), address, size, kind, 0, 1)
        strings += name.encode() + b"\0"
    for name, address, size in data_objects:
        symbols += struct.pack("<IIIBBH", len(strings), address + 0x800000, size, 1, 0, 5)
        strings += name.encode() + b"\0"
    names_at = 52 + len(code)
    strings_at = names_at + len(names)
    symbols_at = strings_at + len(strings)
    section_offset = symbols_at + len(symbols)
    header = struct.pack("<16sHHIIIIIHHHHHH", b"\x7fELF\x01\x01\x01" + bytes(9), 2, 83, 1, base, 0, section_offset, 0, 52, 0, 0, 40, 6 if data_objects else 5, 2)
    sections = bytes(40) + struct.pack("<10I", 1, 1, 6, base, 52, len(code), 0, 0, 2, 0)
    sections += struct.pack("<10I", 7, 3, 0, 0, names_at, len(names), 0, 0, 1, 0)
    sections += struct.pack("<10I", 17, 3, 0, 0, strings_at, len(strings), 0, 0, 1, 0)
    sections += struct.pack("<10I", 25, 2, 0, 0, symbols_at, len(symbols), 3, 1, 4, 16)
    if data_objects:
        sections += struct.pack("<10I", 33, 8, 3, 0x800200, 0, max(address + size for _, address, size in data_objects) - 0x200, 0, 0, 1, 0)
    (directory / "firmware.elf").write_bytes(header + code + names + strings + symbols + sections)


def fixture(directory, base=0x100, subtract=1, omit_zero=False, omit_nonzero=False):
    directory.mkdir(parents=True, exist_ok=True)
    code = bytes((0x12, 0xe0, 0, 0, 0x10 | subtract, 0x50, 0xe9, 0xf7))
    write_elf(directory, base, code, [("gbSdFastCrcSend512", base, len(code), 2)])
    (directory / "avr-nm.txt").write_text(f"{base:08x} 00000008 T gbSdFastCrcSend512\n")
    lines = [f"{base:08x} <gbSdFastCrcSend512>:", f" {base:x}: 12 e0 ldi r17, 0x02", f"{base+2:08x} <.LBB987>:"]
    if not omit_zero:
        lines.append(f" {base+2:x}: 00 00 nop")
    if not omit_nonzero:
        lines.append(f" {base+4:x}: {0x10 | subtract:02x} 50 subi r17, 0x0{subtract}")
    lines.append(f" {base+6:x}: e9 f7 brne .-6 ; 0x{base+2:x} <.LBB987>")
    (directory / "avr-objdump.txt").write_text("\n".join(lines) + "\n")
    return directory / "avr-objdump.txt"


def call_fixture(directory, callee, target=0x200, known=True):
    directory.mkdir(parents=True, exist_ok=True)
    base = 0x100
    code = bytearray(target - base + 2)
    call = bytes((0x0e, 0x94, (target // 2) & 255, (target // 2) >> 8))
    code[:4] = call
    code[4:6] = code[-2:] = b"\x08\x95"
    # A huge nm-derived L0 length used to hide the real callee's identity.
    symbols = [("gbSdFastCrcSend512", base, 6, 2), ("L0\x01", target, 0, 0)]
    nm = f"{base:08x} 00000006 T gbSdFastCrcSend512\n{target:08x} 00001000 t L0\x01\n"
    if known:
        symbols.append((callee, target, 2, 2))
        nm += f"{target:08x} 00000002 t {callee}\n"
    write_elf(directory, base, code, symbols)
    (directory / "avr-nm.txt").write_text(nm)
    path = directory / "avr-objdump.txt"
    path.write_text(f" 100: {call.hex(' ')} call 0x{target:x} ; 0x{target:x} <{callee}>\n 104: 08 95 ret\n")
    return path


def jmp_bytes(address):
    word = address // 2
    return struct.pack("<HH", 0x940c | ((word >> 13) & 0x1f0) | ((word >> 16) & 1), word & 0xffff)


def immediate_bytes(opcode, register, value):
    return struct.pack("<H", {"ldi": 0xe000, "subi": 0x5000, "sbci": 0x4000}[opcode] | ((value & 0xf0) << 4) | ((register - 16) << 4) | (value & 15))


def pointer_fixture(directory, target=0x800, target_name="prefetchWordGBA(unsigned char*)", opcode="ldi", caller=None, sram=False, consumer="HardwareSerial::read()"):
    directory.mkdir(parents=True, exist_ok=True)
    caller = caller or guard.RETRY_TRANSFER + " [clone .constprop.0]"
    encoded = target if sram else target // 2
    register = 24 if sram else 20
    second = "ldi" if opcode == "ldi" else "sbci"
    low = immediate_bytes(opcode, register, encoded & 255)
    high = immediate_bytes(second, register + 1, encoded >> 8)
    body = low + high
    lines = [f" 100: {low.hex(' ')} {opcode} r{register}, 0x{encoded&255:02X}", f" 102: {high.hex(' ')} {second} r{register+1}, 0x{encoded>>8:02X}"]
    if sram:
        call = bytearray(jmp_bytes(0x600)); call[0] |= 2
        lines.append(f" 104: {call.hex(' ')} call 0x600 ; 0x600 <{consumer}>")
        body += call
    lines.append(f" {0x100+len(body):x}: 08 95 ret")
    body += b"\x08\x95"
    code = bytearray(max(0x602, target + 2 if not sram else 0))
    code[0x100:0x100 + len(body)] = body
    symbols = [(caller, 0x100, len(body), 2), (consumer, 0x600, 2, 2)] if sram else [(caller, 0x100, len(body), 2), (target_name, target, 2, 2)]
    write_elf(directory, 0, code, symbols, [(target_name, target, 157)] if sram else ())
    (directory / "avr-nm.txt").write_text("".join(f"{address:08x} {size:08x} T {name}\n" for name, address, size, _ in symbols))
    path = directory / "avr-objdump.txt"
    path.write_text("\n".join(lines) + "\n")
    return path, caller


def sram_fixture(directory, address=0x600, name="counter", size=4, offset=1, store=False, known=True):
    directory.mkdir(parents=True, exist_ok=True)
    raw = struct.pack("<HH", (0x9200 if store else 0x9000) | (24 << 4), address + offset)
    code = raw + b"\x08\x95"
    write_elf(directory, 0x100, code, [("gbSdFastCrcSend512", 0x100, len(code), 2)], [(name, address, size)] if known else ())
    (directory / "avr-nm.txt").write_text("00000100 00000006 T gbSdFastCrcSend512\n")
    path = directory / "avr-objdump.txt"
    operand = f"0x{address+offset:04X}, r24" if store else f"r24, 0x{address+offset:04X}"
    path.write_text(f" 100: {raw.hex(' ')} {'sts' if store else 'lds'} {operand}\n 104: 08 95 ret\n")
    return path


def prologue_fixture(directory, base=0x100, frame=8, trampoline=None, bad_return=False,
                     stub_target=None, helper_name="__prologue_saves__", helper_offset=0, relative=False):
    directory.mkdir(parents=True, exist_ok=True)
    helper = 0x600
    next_address = base + (10 if relative else 12)
    loaded = trampoline if trampoline is not None else next_address
    if bad_return:
        loaded += 2
    def ldi(reg, value):
        return struct.pack("<H", 0xe000 | ((value & 0xf0) << 4) | ((reg - 16) << 4) | (value & 15))
    lines, body = [], bytearray()
    for reg, value in ((26, frame), (27, 0), (30, (loaded // 2) & 255), (31, (loaded // 2) >> 8)):
        raw = ldi(reg, value)
        lines.append(f" {base+len(body):x}: {raw.hex(' ')} ldi r{reg}, 0x{value:02X}")
        body += raw
    if relative:
        raw = struct.pack("<H", 0xc000 | (((helper + helper_offset - (base + 10)) // 2) & 0xfff))
    else:
        raw = jmp_bytes(helper + helper_offset)
    name = helper_name + (f"+0x{helper_offset:x}" if helper_offset else "")
    lines.append(f" {base+8:x}: {raw.hex(' ')} {'rjmp' if relative else 'jmp'} 0x{helper+helper_offset:x} ; 0x{helper+helper_offset:x} <{name}>")
    body += raw + b"\x08\x95"
    lines.append(f" {next_address:x}: 08 95 ret")
    code = bytearray(max(helper + 56, base + len(body)))
    code[base:base + len(body)] = body
    if trampoline is not None:
        code[trampoline:trampoline+4] = jmp_bytes(next_address if stub_target is None else stub_target)
    symbols = [("gbSdFastCrcSend512", base, len(body), 2), (helper_name, helper, 56, 0)]
    write_elf(directory, 0, code, symbols)
    (directory / "avr-nm.txt").write_text(f"{base:08x} {len(body):08x} T gbSdFastCrcSend512\n{helper:08x} 00000038 T {helper_name}\n")
    path = directory / "avr-objdump.txt"
    path.write_text("\n".join(lines) + "\n")
    return path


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

    def test_elf_symbol_ranges_ignore_invented_debug_label_sizes(self):
        code = self.code(call_fixture(self.root / "one", "real_callee"))
        self.assertEqual(code[0], "call <real_callee>")

    def test_different_callees_cannot_collapse_to_same_debug_label(self):
        self.assertNotEqual(self.code(call_fixture(self.root / "one", "callee_A")), self.code(call_fixture(self.root / "two", "callee_B")))

    def test_unknown_target_keeps_address(self):
        self.assertNotEqual(self.code(call_fixture(self.root / "one", "L0", target=0x200, known=False)), self.code(call_fixture(self.root / "two", "L0", target=0x300, known=False)))

    def test_proven_direct_prologue_return_relocates(self):
        self.assertEqual(self.code(prologue_fixture(self.root / "one", base=0x100)), self.code(prologue_fixture(self.root / "two", base=0x200)))

    def test_proven_single_jmp_trampoline_return_relocates(self):
        one = self.code(prologue_fixture(self.root / "one", base=0x20000, trampoline=0x80))
        two = self.code(prologue_fixture(self.root / "two", base=0x21000, trampoline=0x90))
        self.assertEqual(one, two)
        self.assertIn("single-jmp-trampoline", one[2])

    def test_direct_to_trampoline_change_remains_visible(self):
        self.assertNotEqual(self.code(prologue_fixture(self.root / "one")), self.code(prologue_fixture(self.root / "two", trampoline=0x80)))

    def test_frame_size_and_helper_entry_remain_visible(self):
        original = self.code(prologue_fixture(self.root / "one"))
        self.assertNotEqual(original, self.code(prologue_fixture(self.root / "two", frame=9)))
        self.assertNotEqual(original, self.code(prologue_fixture(self.root / "three", helper_offset=2)))

    def test_other_callee_or_nonreturn_immediate_is_not_normalized(self):
        for label, kwargs in (("other", {"helper_name": "other_callee"}), ("bad-return", {"bad_return": True})):
            code = self.code(prologue_fixture(self.root / label, **kwargs))
            self.assertFalse(any("prologue-return" in line for line in code))

    def test_trampoline_to_other_address_is_not_normalized(self):
        code = self.code(prologue_fixture(self.root / "one", trampoline=0x80, stub_target=0x90))
        self.assertFalse(any("prologue-return" in line for line in code))

    def test_jump_width_change_remains_visible(self):
        self.assertNotEqual(self.code(prologue_fixture(self.root / "one")), self.code(prologue_fixture(self.root / "two", relative=True)))

    def pointer_code(self, label, **kwargs):
        path, caller = pointer_fixture(self.root / label, **kwargs)
        return guard.disassembly(path)[caller]

    def test_reviewed_code_pointer_ldi_and_subtract_relocate(self):
        for opcode in ("ldi", "subi"):
            self.assertEqual(self.pointer_code(opcode + "-one", target=0x800, opcode=opcode), self.pointer_code(opcode + "-two", target=0x900, opcode=opcode))

    def test_unreviewed_code_pointer_and_other_caller_remain_raw(self):
        for label, kwargs in (("target", {"target_name": "unreviewed_callee"}), ("caller", {"caller": "gbSdFastCrcSend512"})):
            self.assertNotEqual(self.pointer_code(label + "-one", target=0x800, **kwargs), self.pointer_code(label + "-two", target=0x900, **kwargs))

    def test_code_pointer_target_and_opcode_changes_remain_visible(self):
        original = self.pointer_code("one")
        self.assertNotEqual(original, self.pointer_code("two", target_name="PcLink::sendCommonFastFrame512" + guard.FRAME_SIGNATURE))
        self.assertNotEqual(original, self.pointer_code("three", opcode="subi"))

    def test_sram_object_same_name_size_offset_relocates(self):
        for store in (False, True):
            self.assertEqual(self.code(sram_fixture(self.root / str(store), address=0x600, store=store)), self.code(sram_fixture(self.root / (str(store) + "-moved"), address=0x700, store=store)))

    def test_sram_object_name_size_or_offset_change_remains_visible(self):
        original = self.code(sram_fixture(self.root / "one"))
        for label, kwargs in (("name", {"name": "other_counter"}), ("size", {"size": 3}), ("offset", {"offset": 2})):
            self.assertNotEqual(original, self.code(sram_fixture(self.root / label, **kwargs)))

    def test_unknown_io_address_remains_raw(self):
        self.assertNotEqual(self.code(sram_fixture(self.root / "one", address=0xc6, offset=0, known=False)), self.code(sram_fixture(self.root / "two", address=0xc7, offset=0, known=False)))

    def test_serial_this_pointer_to_reviewed_call_relocates(self):
        self.assertEqual(self.pointer_code("one", target=0x800, target_name="Serial", sram=True), self.pointer_code("two", target=0x900, target_name="Serial", sram=True))

    def test_this_pointer_to_other_callee_or_other_object_remains_raw(self):
        for label, kwargs in (("callee", {"consumer": "other_callee"}), ("object", {"target_name": "other_object"})):
            args = {"target_name": "Serial", "sram": True, **kwargs}
            self.assertNotEqual(self.pointer_code(label + "-one", target=0x800, **args), self.pointer_code(label + "-two", target=0x900, **args))

    def test_rom_callback_body_is_protected(self):
        one = self.pointer_code("one", caller="prefetchWordGBA(unsigned char*)", target=0x800, target_name="ordinary_target")
        two = self.pointer_code("two", caller="prefetchWordGBA(unsigned char*)", target=0x900, target_name="ordinary_target")
        self.assertNotEqual(one, two)


class ReviewedNesRetry(unittest.TestCase):
    def test_only_exact_db_calls_on_reviewed_base(self):
        old = "void readDataLine_NES() {\n" + "\n".join(a for a, _ in guard.NES_DB_EDITS) + "\n}\nvoid hot() {}\n"
        new = old
        for a, b in guard.NES_DB_EDITS:
            new = new.replace(a, b)
        core = guard.NES_DB_PARSER
        base = guard.PHASE53_RETEST_BASE
        self.assertTrue(guard.reviewed_nes_db_delta(base, old, new, core))
        self.assertFalse(guard.reviewed_nes_db_delta("other", old, new, core))
        self.assertFalse(guard.reviewed_nes_db_delta(base, old, new.replace("hot() {}", "hot() { danger(); }"), core))
        self.assertFalse(guard.reviewed_nes_db_delta(base, old, new, core.replace("value << 4", "value << 3")))
        self.assertFalse(guard.reviewed_nes_db_delta(base, old, old, core))

    def test_nes_jump_table_trampolines_must_resolve_to_same_function(self):
        data = bytearray(0x300)
        # Two trampoline pointers followed by known single JMP stubs.
        struct.pack_into("<2H", data, 0x200, 0x20//2, 0x24//2)
        data[0x20:0x24] = jmp_bytes(0x100)
        data[0x24:0x28] = jmp_bytes(0x102)
        targets = guard.nes_table_targets(0, bytes(data), 0x200, 2, 0x100, 8, {0x100: True, 0x102: True})
        self.assertEqual(targets, [("single-jmp-trampoline", 0), ("single-jmp-trampoline", 2)])
        data[0x24:0x28] = jmp_bytes(0x104)
        self.assertIsNone(guard.nes_table_targets(0, bytes(data), 0x200, 2, 0x100, 8, {0x100: True, 0x102: True}))
        data[0x24:0x28] = jmp_bytes(0x100)
        self.assertNotEqual(targets, guard.nes_table_targets(0, bytes(data), 0x200, 2, 0x100, 8, {0x100: True, 0x102: True}))

if __name__ == "__main__":
    unittest.main()
