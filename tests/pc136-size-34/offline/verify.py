"""Verify R34 summary, AVR images, linked messages and direct 32-bit state accesses."""

import json
from pathlib import Path
import re
import runpy
import sys
import struct

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent / "pc136-size-33"
R32 = runpy.run_path(str(OLD / "offline/verify.py"))["R32"]
R31 = R32["R31"]
image = R31["image"]


packed = R32["packed"]


def programmer_checks(folder):
    # Only three messages are pooled. Check both the contents and ownership
    # of every other compressed and uncompressed message.
    old, new = [packed(folder, mode) for mode in ("before", "both")]
    for original, shared in [
        ("read_Eprom()", "readProgrammerWords(bool)"),
        ("readFlash16()", "readProgrammerWords(bool)"),
        ("verify_Eprom()", "verifyProgrammerWords(bool)"),
        ("verifyFlash16()", "verifyProgrammerWords(bool)"),
        ("epromMenu()", "showProgrammerTime(bool)"),
        ("flashromMenu16()", "showProgrammerTime(bool)"),
    ]:
        changed = [(owner, data) for owner, data in list(old)
                   if owner == original + "::encoded" and (shared + "::encoded", data) in new]
        assert len(changed) == (2 if original == "verify_Eprom()" else 1), (original, changed)
        for previous, data in changed:
            assert old.pop((previous, data)) == 1
            old[shared + "::encoded", data] = 1
    assert old == new, (old-new, new-old)
    a, b = [R31["raw_messages"](folder, mode) for mode in ("before", "both")]
    for owner in ("flashromMenu8()", "flashromMenu16()", "epromMenu()"):
        assert a[0].pop((owner, b"s")) == 1
    a[0]["showProgrammerTime(bool)", b"s"] = 1
    assert a == b

    # Check the pin-level accessors and the order of the CFI probes on each board.
    code = runpy.run_path(str(HERE.parents[1] / ".github/scripts/pc136-linked.py"))
    names = {"readWord_Eprom(unsigned long)", "readWord_Flash(unsigned long)",
             "writeWord_Flash(unsigned long, unsigned int)", "writeByte_Flash(unsigned long, unsigned char)",
             "readByte_Flash(unsigned long)"}
    code["SUPPORT_FUNCTIONS"].update(names)

    def bus(mode):
        path = folder / mode / "avr-objdump.txt"
        instructions = [x for x in path.read_text().splitlines() if re.match(r"^\s*[a-f0-9]+:\s+", x)]
        addresses = []
        for i, line in enumerate(instructions):
            if not re.search(r"\br?call\b.*<readByte_Flash\(unsigned long\)>", line):
                continue
            values = re.findall(r"\bldi\s+r22, 0x([0-9A-F]+)", "\n".join(instructions[i-4:i]))
            if values and values[-1] in ("24", "22", "20", "12", "11", "10"):
                addresses.append(values[-1])
        assert addresses == ["24", "22", "20", "12", "11", "10", "12", "11", "10"], addresses
        disassembly = code["disassembly"](path)
        return {name: disassembly[name] for name in names}

    assert bus("before") == bus("both"), folder


def check_calls(folder):
    R31["R30"]["check_calls"](folder)
    if "programmer" in folder.name:
        programmer_checks(folder)
    else:
        assert packed(folder, "before") == packed(folder, "both")
        assert R31["raw_messages"](folder, "before") == R31["raw_messages"](folder, "both")
    listing = (folder / "both/avr-objdump.txt").read_text(errors="replace")
    calls = re.findall(r"\br?(?:call|jmp)\s+[^<\n]*<PackedUi::(\w+)\(", listing)
    assert len(calls) >= 200 and calls.count("emitMessage") >= 4 and calls.count("packedMessage") >= 2
    # Match the entire body, including register order and addresses, to four
    # LDS or STS instructions and RET. No scratch RAM or extra bus operations.
    data = (folder / "both-loader-check.bin").read_bytes()
    nm = (folder / "both/avr-nm.txt").read_text()
    fields = {
        name: int(a, 16) - 0x800000
        for a, name in re.findall(
            r"^(\w+) 00000004 [Bb] (cartSize|sramSize|fileSize|writeErrors|flashSize)$", nm, re.M
        )
    }
    found = set()
    for a, n, op, name in re.findall(
        r"^(\w+) (\w+) [Tt] (?:unsigned long|void) (load|store)State32<(\w+)>\(", nm, re.M
    ):
        start, size = int(a, 16), int(n, 16)
        opcode = 0x9000 if op == "load" else 0x9200
        expected = (
            b"".join(struct.pack("<HH", opcode | ((22 + i) << 4), fields[name] + i) for i in range(4))
            + b"\x08\x95"
        )
        assert data[start : start + size] == expected, (folder, op, name)
        assert (op, name) not in found
        found.add((op, name))
    expected = {("load", x) for x in ("cartSize", "sramSize", "fileSize", "writeErrors")}
    expected.update(("store", x) for x in ("cartSize", "sramSize", "writeErrors"))
    if folder.name.endswith("-programmer-1"):
        expected.update({("load", "flashSize"), ("store", "flashSize"), ("store", "fileSize")})
        assert not re.search(r" [Tt] (?:sprintf|vfprintf)$", nm, re.M)
    assert found == expected, (folder, found)
    return dict(state_accessors=len(found), packed_calls=len(calls))


def programmer_guard(folder, guard):
    """R34 moves sdBuffer back six bytes on each board. Only its low byte changes."""
    assert guard["status"] == "review_required"
    assert guard["baseline_build_valid"] and guard["head_build_valid"]
    assert not guard["pc_changes"] and not guard["kernel_changes"]
    assert guard["compared_pc_function_count"] >= 24 and guard["compared_support_function_count"] == 11
    assert guard["compared_kernel_count"] == (18 if "HW3" in folder.name else 0)
    prg = "dumpPRG(unsigned int, unsigned int)"
    chr_bank = "dumpBankCHR(unsigned int, unsigned int)"
    assert sorted(guard["support_changes"]) == [chr_bank, prg]
    avr = runpy.run_path(str(HERE.parent / "pc136-size-27/offline/verify.py"))["avr"]
    addresses = []
    expected = {"usual-HW3-programmer-1": [0x12fe, 0x12f8], "usual-HW5-programmer-1": [0x1478, 0x1472]}
    instructions = []
    for mode in ("before", "both"):
        path = folder / mode
        ((addr, size),) = [(a, n) for a, n, k in avr["elf_sram_objects"](path / "firmware.elf")
                           if k == "sdBuffer"]
        assert size == 512
        addresses.append(addr)
        report = json.loads((path / "protected.json").read_text())
        assert report["status"] == "ok"
        code = report["functions"]
        p, c = code[prg], code[chr_bank]
        assert (len(p), len(c)) == (25, 48)
        # The linked checker validates the disassembly against the ELF.
        # Verify both bytes of each address before comparing the remaining instructions.
        assert p[7:10] == [f"ldi r16, 0x{addr & 255:02X}", f"ldi r17, 0x{addr >> 8:02X}", "movw r24, r28"]
        assert p[11:18] == [
            "movw r30, r16", "st Z+, r24", "movw r16, r30", "adiw r28, 0x01",
            f"ldi r31, 0x{(addr + size) >> 8:02X}", f"cpi r16, 0x{(addr + size) & 255:02X}", "cpc r17, r31",
        ]
        assert c[19:23] == [
            f"ldi r18, 0x{addr & 255:02X}", f"ldi r19, 0x{addr >> 8:02X}", "std Y+1, r18", "std Y+2, r19",
        ]
        instructions.append((p[:7] + p[8:16] + p[17:], c[:19] + c[20:]))
    assert addresses == expected[folder.name]
    assert instructions[0] == instructions[1]
    return addresses


def main(root):
    rows = []
    for name, count in [("measurements.json", 101), ("programmers.json", 2)]:
        batch = json.loads((root / name).read_text())
        if (HERE / name).exists():
            assert batch == json.loads((HERE / name).read_text())
        assert len(batch) == count
        rows.extend(batch)
    prev = json.loads((OLD / "measurements.json").read_text()) + json.loads(
        (OLD / "programmers.json").read_text()
    )
    request = json.loads((HERE / "request.json").read_text())
    assert len(rows) == len(prev) == len({r["key"] for r in rows}) == 103
    for i, (row, old) in enumerate(zip(rows, prev)):
        assert row["key"] == old["key"] and row["before"] == old["both"] and row["pass"]
        assert row["both"]["flash"] < row["before"]["flash"] and row["both"]["ram"] <= row["before"]["ram"]
        if 8 <= i < 101:
            continue
        shard = i if i < 8 else i - 101 + 16
        batches = list(root.glob(f"measurements-{shard}-attempt-*"))
        batch = max(batches, key=lambda p: int(p.name.split("-")[-1])) if batches else root
        folder = batch / row["key"]
        assert row == json.loads((batch / f"shard-{shard}.json").read_text())[0]
        guard = json.loads((folder / "both/protected-comparison.json").read_text())
        assert guard == row["guard"]
        assert guard["head"] == request["candidates"][0]["head"] and guard["baseline"] == request["base"]
        addr = image(folder, "both", row["both"])
        previous = image(folder, "before", row["before"])
        if i >= 101:
            assert programmer_guard(folder, guard) == row["sdBuffer"] == [previous, addr]
        else:
            assert guard["status"] == "ok"
            assert not any(guard[k] for k in ("support_changes", "kernel_changes", "pc_changes"))
            assert guard["compared_pc_function_count"] >= 24 and guard["compared_support_function_count"] == 11
            assert previous == addr
        print(row["key"], hex(addr), check_calls(folder))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
