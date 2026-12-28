"""Measure R37 against R36 with all three Flash modules and the usual 14 systems."""
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "pc136-all-cores"))
import survey

REQUEST = json.loads((HERE / "request.json").read_text())
BASE = REQUEST["base"]
HEAD = REQUEST["candidates"][0]["head"]
LINKED = ROOT / ".github/scripts/pc136-linked.py"
GROUPS = ("usual14", "disabled")
R36 = {
    "HW3": {"usual14": (245210, 5038), "disabled": (242738, 4874)},
    "HW5": {"usual14": (242692, 5418), "disabled": (240028, 5252)},
}


def check_menus(before, after):
    # Compare the actual R36 pointer lists to the R37 AVR bytes.
    def load(folder):
        nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
        data = (folder / "linked.bin").read_bytes()
        objects = {name: (int(a, 16), int(n, 16)) for a, n, name in
                   re.findall(r"^(\w+) (\w+) [Tt] (.+)$", nm, re.M)}
        return data, objects

    old, old_objects = load(before)
    new, objects = load(after)

    def read(image, locations, key):
        addr, size = locations[key]
        assert 0 < addr < addr + size <= 65536, key
        return image[addr:addr+size]

    strings = read(new, objects, "PackedMenu::phrases")
    offsets = read(new, objects, "PackedMenu::positions")
    assert len(offsets) == 32
    menus = [key for key in objects if key.endswith("Packed")]
    assert len(menus) == 55, menus
    total = 0
    for name in menus:
        refs = read(old, old_objects, name.removesuffix("Packed"))
        assert len(refs) % 2 == 0
        expected = []
        for i in range(0, len(refs), 2):
            start = int.from_bytes(refs[i:i+2], "little")
            end = old.index(0, start, 65536)
            expected.append(old[start:end][:19])
        actual, row = [], bytearray()
        for value in read(new, objects, name):
            code = value & 127
            if code < 32:
                start = offsets[code]
                row.extend(strings[start:strings.index(0, start)])
            else:
                row.append(code)
            assert len(row) < 20, name
            if value & 128:
                actual.append(bytes(row))
                row.clear()
        assert not row and actual == expected, name
        total += len(actual)
    print("R37 verified", len(menus), "linked menus and", total, "rows")


def check_data(folder):
    # All UI reads and chip label pointers use 16-bit Flash addresses.
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    objects = [(int(addr, 16), int(size, 16), name) for addr, size, name in
               re.findall(r"^(\w+) (\w+) [Tt] (.+)$", nm, re.M)
               if name.endswith(("::encoded", "::edges")) or
               name in ("PackedUi::dictionary", "PackedUi::offsets") or
               name.startswith("identifyCommonFlash(bool)::chip")]
    # R48 groups ordinary messages into 32 independently addressable
    # streams. Validate the complete index here. R48 also decodes every
    # label against the R47 image. Chip pointers remain independent.
    pages = [(int(a, 16), int(n, 16), name) for a, n, name in
             re.findall(r"^(\w+) (\w+) [Tt] (PackedUi::page(?:s|\d+))$", nm, re.M)]
    if pages:
        assert len(pages) == 33
        addresses = {name: a for a, _, name in pages}
        (start, size), = [(a, n) for a, n, k in pages if k == "PackedUi::pages"]
        assert size == 64
        index = (folder / "linked.bin").read_bytes()[start:start+size]
        assert index == b"".join(addresses[f"PackedUi::page{i}"].to_bytes(2, "little") for i in range(32))
        assert not re.search(r" [BbDd] PackedUi::(?:page\d+|pages|keys)$", nm, re.M)
        objects.extend(pages)
    else:
        assert sum(name.endswith("::encoded") for _, _, name in objects) > 400
    assert all(0 < addr < addr + size <= 65536 for addr, size, _ in objects)
    labels = {a for a, n, name in objects if re.search(r"::chip[0-9A-F]{4}$", name)}
    assert len(labels) == 24
    (start, length), = [(a, n) for a, n, name in objects if name.endswith("::chips")]
    assert length == 29 * 6
    data = (folder / "linked.bin").read_bytes()
    pointers = [int.from_bytes(data[i+4:i+6], "little") for i in range(start, start+length, 6)]
    assert set(pointers) == labels
    assert {"PackedUi::dictionary", "PackedUi::offsets"} <= {name for _, _, name in objects}
    assert not re.search(r" [BbDd] .*::(?:encoded|edges|dictionary|offsets|chips|chip[0-9A-F]{4})$", nm, re.M)


def compare_protected(folder):
    before, after = folder / "before", folder / "combined"
    sp.run([sys.executable, LINKED, before, after, "fast14", "--nes"], check=True)
    guard = json.loads((after / "protected-comparison.json").read_text())
    assert guard["baseline"] == BASE and guard["head"] == HEAD
    assert guard["compared_support_function_count"] == 11 and guard["compared_pc_function_count"] >= 24
    assert guard["compared_kernel_count"] == (18 if "HW3" in folder.name else 0)
    assert not guard["kernel_changes"] and not guard["pc_changes"]
    check_data(after)
    check_menus(before, after)
    if guard["status"] == "ok":
        return "ok"

    # As in R33/R34, a new SRAM layout may move the 512-byte buffer.
    # Keep the raw diff. Verify all six immediate operands against the linked
    # objects, then compare every other instruction in the two functions.
    prg = "dumpPRG(unsigned int, unsigned int)"
    chr_bank = "dumpBankCHR(unsigned int, unsigned int)"
    assert guard["status"] == "review_required" and guard["baseline_build_valid"] and guard["head_build_valid"]
    assert sorted(guard["support_changes"]) == [chr_bank, prg]
    objects = runpy.run_path(str(LINKED))["elf_sram_objects"]
    code, addresses = [], []
    for path in (before, after):
        (addr, size), = [(a, n) for a, n, k in objects(path / "firmware.elf") if k == "sdBuffer"]
        assert size == 512
        addresses.append(addr)
        report = json.loads((path / "protected.json").read_text())
        assert report["status"] == "ok"
        p, c = report["functions"][prg], report["functions"][chr_bank]
        assert p[7:10] == [f"ldi r16, 0x{addr & 255:02X}", f"ldi r17, 0x{addr >> 8:02X}", "movw r24, r28"]
        assert p[11:18] == [
            "movw r30, r16", "st Z+, r24", "movw r16, r30", "adiw r28, 0x01",
            f"ldi r31, 0x{(addr + size) >> 8:02X}", f"cpi r16, 0x{(addr + size) & 255:02X}", "cpc r17, r31",
        ]
        assert c[19:23] == [
            f"ldi r18, 0x{addr & 255:02X}", f"ldi r19, 0x{addr >> 8:02X}", "std Y+1, r18", "std Y+2, r19",
        ]
        code.append((p[:7] + p[9:15] + p[17:], c[:19] + c[21:]))
    assert code[0] == code[1] and addresses[0] != addresses[1]
    return "verified sdBuffer 0x%04x -> 0x%04x" % tuple(addresses)


def measure(ide, board, group):
    cores = survey.USUAL
    opts = set() if group == "disabled" else {"CONTROLLERTEST"}
    cases = [(group + "-" + m, cores, opts) for m in ("before", "combined")]
    evidence = survey.OUT / (board + "-" + group)
    tools_output = ide.parents[1]

    # Only existing files require swapping. CompactMenus.h has no
    # includes in the R36 firmware and is only referenced by R37.
    changed = sp.check_output(["git", "diff", "--name-only", "--diff-filter=M",
                               BASE, HEAD, "--", "Cart_Reader/"], cwd=ROOT, text=True).splitlines()
    assert "Cart_Reader/Cart_Reader.ino" in changed and "Cart_Reader/Config.h" not in changed

    def stage(src, name):
        rev = BASE if name.endswith("-before") else HEAD
        for path in changed:
            (src / Path(path).relative_to("Cart_Reader")).write_bytes(
                sp.check_output(["git", "show", rev + ":" + path], cwd=ROOT))

    def inspect(row, elf, tools):
        assert elf.exists()
        mode = row["name"].rsplit("-", 1)[1]
        binary = tools_output / "linked.bin"
        sp.run([tools / "avr-objcopy.exe", "-O", "binary", "-j", ".text", "-j", ".data", elf, binary], check=True)
        data = binary.read_bytes()
        assert row["flash"] == len(data)
        row["sha256"] = hashlib.sha256(data).hexdigest()
        if group != "usual14" or mode not in ("before", "combined"):
            return
        dest = evidence / mode
        dest.mkdir(parents=True)
        (dest / "size.json").write_text(json.dumps(dict(board=board, commit=BASE if mode == "before" else HEAD)))
        shutil.copyfile(elf, dest / "firmware.elf")
        (dest / "linked.bin").write_bytes(data)
        for exe, flags, path in [
            ("avr-nm", ["-S", "--size-sort", "-C"], dest / "avr-nm.txt"),
            ("avr-objdump", ["-d", "-z", "-C"], dest / "avr-objdump.txt"),
        ]:
            path.write_bytes(sp.check_output([tools / (exe + ".exe"), *flags, elf]))
        if board == "HW3" and mode == "before":
            (evidence / "before-loader-check.bin").write_bytes(data)
            (evidence / "before-symbols.txt").write_bytes(sp.check_output(
                [tools / "avr-nm.exe", "-S", "--size-sort", "--radix=d", "--demangle", elf]))

    survey.build_profiles(ide, board, cases, stage, inspect)
    if group == "usual14":
        verdict = compare_protected(evidence)
        print("R37 protected", board, verdict)
        if board == "HW3":
            sp.run([sys.executable, HERE.parent / "pc136-size-15/check-oled.py",
                    ide / "portable/sketchbook/libraries/U8g2/src/clib", evidence,
                    "before", "--controller"], check=True)
        (evidence / "checks.txt").write_text(verdict)


def summary():
    table = ["| Board | Profile | Variant | Flash (B) | Saved (B) | RAM (B) | Evidence | Status |",
             "|---|---|---|---:|---:|---:|---|---|"]
    errors = []
    for board in survey.LIMITS:
        for group in GROUPS:
            baseline = R36[board][group]
            for mode in ("before", "combined"):
                key = "-".join((board, group, mode))
                path = survey.OUT / (key + ".json")
                if not path.exists():
                    errors.append("Missing " + key)
                    continue
                row = json.loads(path.read_text())
                if "flash" not in row or row["status"] == "build-error":
                    errors.append(key + " build error")
                    print(key, row.get("diagnostic"))
                    continue
                flash, ram = row["flash"], row["ram"]
                saved = baseline[0] - flash
                table.append(f"| {board} | {group} | {mode} | {flash} | {saved} | {ram} | {row['source']} | {row['status']} |")
                if mode == "before" and (flash, ram) != baseline:
                    errors.append(key + " baseline mismatch")
                opts = survey.FLASH | ({"CONTROLLERTEST"} if group == "usual14" else set())
                if row["cores"] != sorted(survey.USUAL) or row["extras"] != sorted(opts):
                    errors.append(key + " unexpected configuration")
                if mode == "combined":
                    if board == "HW3" and group == "usual14" and saved < 1000:
                        errors.append("HW3 target missed (less than 1,000 bytes saved)")
                    if saved <= 0 or ram > baseline[1]:
                        errors.append(key + " no saving or static RAM growth")
                    if row["status"] != "fits" or row["source"] != "ELF" or flash > survey.LIMITS[board]:
                        errors.append(key + " exceeds loader limit or lacks a linked image")
                    table.append(f"| {board} | {group} | Remaining | {survey.LIMITS[board] - flash} | | | | |")
            if group == "usual14":
                check = survey.OUT / (board + "-" + group) / "checks.txt"
                if not check.exists():
                    errors.append(board + " protected checks incomplete")
                else:
                    table.append(f"| {board} | protected | {check.read_text()} | | | | | |")
    table += ["", "Both profiles use all 14 systems with FLASH, FLASH8 and FLASH16.",
              "Only the disabled control omits CONTROLLERTEST. Savings are cumulative from R36.", *errors]
    text = "\n".join(table)
    print(text)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
        print(text, file=f)
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    if sys.argv[1] == "summary":
        summary()
    else:
        measure(Path(sys.argv[1]), sys.argv[2], sys.argv[3])
