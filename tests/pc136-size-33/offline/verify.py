"""Verify R33 summary, AVR images, linked messages and direct 32-bit state accesses."""

import json
from pathlib import Path
import re
import runpy
import sys
import struct

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent / "pc136-size-32"
R32 = runpy.run_path(str(OLD / "offline/verify.py"))
R31 = R32["R31"]
avr = runpy.run_path(str(HERE.parent / "pc136-size-26/offline/verify.py"))["avr"]
image = R31["image"]


packed = R32["packed"]


def check_calls(folder):
    R31["R30"]["check_calls"](folder)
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
    """Verify the only changed operands against both ELF files, without masking raw differences."""
    prg = "dumpPRG(unsigned int, unsigned int)"
    chr_bank = "dumpBankCHR(unsigned int, unsigned int)"
    assert (
        guard["status"] == "review_required" and guard["baseline_build_valid"] and guard["head_build_valid"]
    )
    assert not guard["pc_changes"] and not guard["kernel_changes"]
    assert sorted(guard["support_changes"]) == [chr_bank, prg]
    assert guard["compared_support_function_count"] == 11 and guard["compared_pc_function_count"] >= 24
    assert guard["compared_kernel_count"] == (18 if "HW3" in folder.name else 0)

    def load(mode):
        path = folder / mode
        ((addr, size),) = [
            (a, n) for a, n, k in avr["elf_sram_objects"](path / "firmware.elf") if k == "sdBuffer"
        ]
        assert size == 512
        report = json.loads((path / "protected.json").read_text())
        assert report["status"] == "ok"
        code = report["functions"]
        # The linked checker has already matched every disassembled opcode to the ELF.
        # Prove the three immediate pairs are the buffer start and one-past-end.
        p, c = code[prg], code[chr_bank]
        assert p[7:10] == [f"ldi r16, 0x{addr & 255:02X}", f"ldi r17, 0x{addr >> 8:02X}", "movw r24, r28"]
        assert p[11:18] == [
            "movw r30, r16",
            "st Z+, r24",
            "movw r16, r30",
            "adiw r28, 0x01",
            f"ldi r31, 0x{(addr + size) >> 8:02X}",
            f"cpi r16, 0x{(addr + size) & 255:02X}",
            "cpc r17, r31",
        ]
        assert c[19:23] == [
            f"ldi r18, 0x{addr & 255:02X}",
            f"ldi r19, 0x{addr >> 8:02X}",
            "std Y+1, r18",
            "std Y+2, r19",
        ]
        return addr, p, c

    a, p, c = load("before")
    b, q, d = load("both")
    assert a - b == 48
    assert p[:7] + p[9:15] + p[17:] == q[:7] + q[9:15] + q[17:]
    assert c[:19] + c[21:] == d[:19] + d[21:]
    return [a, b]


def main(root):
    rows = []
    for name, count in [("measurements.json", 101), ("programmers.json", 2)]:
        batch = json.loads((root / name).read_text())
        if (HERE / name).exists():
            assert batch == json.loads((HERE / name).read_text())
        assert len(batch) == count
        rows.extend(batch)
    prev = json.loads((OLD / "measurements.json").read_text()) + json.loads(
        (HERE / "programmer-base.json").read_text()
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
        if i < 8:
            assert guard["status"] == "ok"
            assert not any(guard[k] for k in ("support_changes", "kernel_changes", "pc_changes"))
            assert (
                guard["compared_pc_function_count"] >= 24 and guard["compared_support_function_count"] == 11
            )
            assert image(folder, "before", row["before"]) == addr
        else:
            # The R32 HW3 baseline intentionally exceeds its loader. It is never uploaded to a device.
            import hashlib

            raw = (folder / "before-loader-check.bin").read_bytes()
            assert (
                len(raw) == old["both"]["flash"] and hashlib.sha256(raw).hexdigest() == old["both"]["sha256"]
            )
            assert programmer_guard(folder, guard) == row["sdBuffer"] and row["sdBuffer"][1] == addr
        print(row["key"], hex(addr), check_calls(folder))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
