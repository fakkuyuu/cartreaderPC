"""Remeasure R39, the PC and SD identification fix and R40 in the same IDE."""
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import sys
import struct

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "pc136-all-cores"))
import survey
sys.path.insert(0, str(HERE))
import font

REQUEST = json.loads((HERE / "request.json").read_text())
BASE = REQUEST["base"]
HEAD = REQUEST["candidates"][0]["head"]
LINKED = ROOT / ".github/scripts/pc136-linked.py"
GROUPS = ("usual14", "disabled")
PREVIOUS = "62c8003bfa7e715bf8dbdd0fbc2d36da1e2d76f3"
REVISIONS = {"previous": PREVIOUS, "before": BASE, "combined": HEAD}
R39 = {
    "HW3": {"usual14": (242736, 5028), "disabled": (240262, 4864)},
    "HW5": {"usual14": (234970, 5275), "disabled": (232274, 5109)},
}
check_data = runpy.run_path(str(HERE.parent / "pc136-size-37/measure.py"))["check_data"]


def check_image(folder):
    check_data(folder)
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    data = (folder / "linked.bin").read_bytes()
    menus, loads, seen = {}, set(), set()
    for a, n, key in re.findall(r"^(\w+) (\w+) [Tt] (.+)$", nm, re.M):
        addr, size = int(a, 16), int(n, 16)
        if key.endswith("Packed") or key in ("PackedMenu::phrases", "PackedMenu::positions"):
            assert 0 < addr < addr + size <= 65536
            menus[key] = data[addr:addr+size]
        if key in ("readByte_Flash(unsigned long)", "writeByte_Flash(unsigned long, unsigned char)"):
            # Three groups of six NOPs per byte access, on instruction boundaries.
            words = struct.unpack_from("<%dH" % (size // 2), data, addr)
            pattern = "".join("N" if w == 0 else "." for w in words)
            assert re.findall("N{2,}", pattern) == ["N" * 6] * 3, key
            seen.add(key)
        match = re.search(r" loadState16<.+, (\w+)>\(\)$", key)
        if match:
            name = match[1]
            ram = re.search(r"^(\w+) 00000002 [BbDd] " + name + "$", nm, re.M)
            start = int(ram[1], 16) - 0x800000
            # Exactly LDS r24,field / LDS r25,field+1 / RET.
            assert data[addr:addr+size] == struct.pack("<5H", 0x9180, start, 0x9190, start+1, 0x9508)
            loads.add(name)
    assert len(menus) == 57 and len(seen) == 2
    assert loads == {"flashid", "numBanks", "romType", "romSize"}
    return menus


def compare_protected(folder, base=BASE, head=HEAD):
    before, after = folder / "before", folder / "combined"
    sp.run([sys.executable, LINKED, before, after, "fast14", "--nes"], check=True)
    guard = json.loads((after / "protected-comparison.json").read_text())
    assert guard["baseline"] == base and guard["head"] == head
    assert guard["compared_support_function_count"] == 11 and guard["compared_pc_function_count"] >= 24
    assert guard["compared_kernel_count"] == (18 if "HW3" in folder.name else 0)
    assert not guard["kernel_changes"] and not guard["pc_changes"]
    assert check_image(before) == check_image(after)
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
    cases = [(group + "-" + m, cores, opts) for m in REVISIONS]
    evidence = survey.OUT / (board + "-" + group)
    tools_output = ide.parents[1]

    # Replace only files that differ from the checked-out candidate.
    # The four new headers belong only to the R40 candidate.
    changes = sp.check_output(["git", "diff", "--name-status", PREVIOUS, HEAD, "--", "Cart_Reader/"],
                              cwd=ROOT, text=True).splitlines()
    files = dict(line.split("\t")[::-1] for line in changes)
    assert {k for k, code in files.items() if code != "M"} == {
        "Cart_Reader/" + name + ".h" for name in ("ReaderClockRegisters", "ReaderFont", "ReaderGraphics", "Hw5Lcd")
    }
    assert "Cart_Reader/Config.h" not in files and set(files.values()) == {"M", "A"}

    def stage(src, name):
        rev = REVISIONS[name.rsplit("-", 1)[1]]
        for path, status in files.items():
            dest = src / Path(path).relative_to("Cart_Reader")
            if rev != HEAD and status == "A":
                dest.unlink(missing_ok=True)
            else:
                dest.write_bytes(sp.check_output(["git", "show", rev + ":" + path], cwd=ROOT))

    def inspect(row, elf, tools):
        assert elf.exists()
        mode = row["name"].rsplit("-", 1)[1]
        binary = tools_output / "linked.bin"
        sp.run([tools / "avr-objcopy.exe", "-O", "binary", "-j", ".text", "-j", ".data", elf, binary], check=True)
        data = binary.read_bytes()
        assert row["flash"] == len(data)
        row["sha256"] = hashlib.sha256(data).hexdigest()
        row["commit"] = REVISIONS[mode]
        if mode == "previous":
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
        # Exercise the regression shipped with 65d90146 in every integrated
        # and candidate image, including the controller-off builds.
        sp.run([sys.executable, "-X", "utf8", HERE.parent / "dump-failure/check-linked.py", dest], check=True)
        symbols = (dest / "avr-nm.txt").read_text(encoding="utf-8-sig")
        assert re.search(r"^\w+ 00000042 [Bb] dumpFolder\s*$", symbols, re.M)
        assert b"_DUMPFAIL\0" in data and b"[DUMPFAIL]" in data
        assert "ReaderBus::" in symbols
        if board == "HW3":
            for token in (" T __vector_39", " t twi_stop", " b twi_masterBuffer"):
                assert (token in symbols) == (mode == "before"), token
        if mode == "combined":
            expected = font.pack(font.read_font(evidence / "before", "u8g2_font_haxrcorp4089_tr"))
            assert (ROOT / "Cart_Reader/ReaderFont.h").read_text() == font.header(expected)
            assert font.read_font(dest, "readerFont") == expected
            assert " u8g2_font_haxrcorp4089_tr" not in symbols
        if mode == "before":
            (evidence / "before-loader-check.bin").write_bytes(data)
            (evidence / "before-symbols.txt").write_bytes(sp.check_output(
                [tools / "avr-nm.exe", "-S", "--size-sort", "--radix=d", "--demangle", elf]))

    survey.build_profiles(ide, board, cases, stage, inspect)
    display = [sys.executable, HERE.parent / "pc136-size-15/check-oled.py",
               ide / "portable/sketchbook/libraries/U8g2/src/clib", evidence, "before",
               "--reader-bus" if board == "HW3" else "--lcd", "--packed"]
    if group == "usual14":
        display.append("--controller")
    sp.run(display, check=True)
    if group == "usual14":
        verdict = compare_protected(evidence)
        print("R40 protected", board, verdict)
        if board == "HW3":
            sp.run([sys.executable, HERE / "registers.py",
                    ide / "portable/sketchbook/libraries/Etherkit_Si5351/src"], check=True)
            sp.run([sys.executable, HERE.parent / "pc136-size-39/check-bus.py",
                    ide / "portable/sketchbook/libraries/Etherkit_Si5351/src"], check=True)
            sp.run([sys.executable, HERE.parent / "pc136-size-15/check-oled.py",
                    ide / "portable/sketchbook/libraries/U8g2/src/clib", evidence,
                    "before", "--controller", "--reader-bus"], check=True)
        (evidence / "checks.txt").write_text(verdict)


def summary():
    table = ["## PC136 R40", "",
             "14 systems with FLASH, FLASH8 and FLASH16. All sizes in bytes.",
             "Fix cost = integrated minus R39. Saving = integrated minus R40.", "",
             "| Board | Controller | R39 Flash | Integrated Flash | Fix cost | R40 Flash | Saved | Free | R39 RAM | Integrated RAM | RAM cost | R40 RAM | RAM saved |",
             "|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|"]
    errors, checks, measured = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group in GROUPS:
            controller = group == "usual14"
            options = survey.FLASH | ({"CONTROLLERTEST"} if controller else set())
            rows = {}
            profile = board + "-" + group
            for mode, revision in REVISIONS.items():
                key = profile + "-" + mode
                path = survey.OUT / (key + ".json")
                row = json.loads(path.read_text()) if path.exists() else {}
                if (row.get("commit") != revision or row.get("source") != "ELF" or
                        row.get("status") != "fits" or row.get("board") != board or
                        row.get("name") != group + "-" + mode or
                        row.get("cores") != sorted(survey.USUAL) or row.get("extras") != sorted(options)):
                    errors.append(key + " missing, unexpected build or overflow")
                    continue
                rows[mode] = (row["flash"], row["ram"])
                if mode == "before":
                    measured[profile] = {k: row[k] for k in ("commit", "flash", "ram", "sha256", "cores", "extras")}
            if len(rows) != len(REVISIONS):
                continue
            if rows["previous"] != R39[board][group]:
                errors.append(profile + " R39 reference mismatch")
            prev, prev_ram = rows["previous"]
            base, base_ram = rows["before"]
            size, ram = rows["combined"]
            saved = base - size
            if saved <= 0 or ram > base_ram:
                errors.append(profile + " no saving or static RAM growth")
            if board == "HW3" and controller and saved < 1000:
                errors.append("HW3 controller target missed (less than 1,000 bytes saved)")
            toggle = "on" if controller else "off"
            table.append(f"| {board} | {toggle} | {prev} | {base} | {base-prev:+} | {size} | {saved} | "
                         f"{limit-size} | {prev_ram} | {base_ram} | {base_ram-prev_ram:+} | {ram} | {base_ram-ram} |")
            if controller:
                path = survey.OUT / profile / "checks.txt"
                if path.exists():
                    checks.append(f"{board} protected checks passed ({path.read_text()})")
                else:
                    errors.append(board + " protected checks incomplete")
    (survey.OUT / "baseline.json").write_text(json.dumps(measured, indent=2))
    table += ["", "Actions baseline: `" + BASE + "`. Local measurements are excluded.", "", *checks, *errors]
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
