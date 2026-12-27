"""Rebuild R40 and R41 with the portable linker and the same four profiles."""
import ast
from collections import Counter, defaultdict
import json
import os
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "pc136-size-40"))
import measure as r40
from measure import survey, font

REQUEST = json.loads((HERE / "request.json").read_text())
CANDIDATE, = REQUEST["candidates"]
BASE, HEAD = REQUEST["base"], CANDIDATE["head"]
REVISIONS = {"before": BASE, "combined": HEAD}
R40 = {
    "HW3": {"usual14": (241408, 4879), "disabled": (238936, 4715)},
    "HW5": {"usual14": (232544, 5207), "disabled": (230090, 5041)},
}


def source():
    def read(rev, name):
        return sp.check_output(["git", "show", rev + ":Cart_Reader/" + name], cwd=ROOT)

    loops = read(BASE, "CompactLoops.h")
    assert loops.endswith(b"#endif\n")
    assert read(HEAD, "CompactLoops.h") == loops[:-7] + b'\n#include "CompactLayout.h"\n#endif\n'
    layout = read(HEAD, "CompactLayout.h").decode()
    declarations = re.findall(r"\b(\w+)\([^;\n]*?\) PC136_NEAR\((\w+)\);", layout)
    assert [name for name, group in declarations] == CANDIDATE["functions"]
    assert len(dict(declarations)) == len(declarations) == 167
    assert len({group for name, group in declarations}) == 14
    assert "{" not in layout and "}" not in layout
    assert layout.count("__attribute__") == 1
    assert '#define PC136_NEAR(group) __attribute__((section(".text.pc136." #group)))' in layout


def calls(folder):
    # The linker can fold identical routines. Use all aliases at each
    # address as the identity, independently of objdump's preferred label.
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    targets = defaultdict(list)
    selected = set(CANDIDATE["functions"])
    for addr, name in re.findall(r"^(\w+) \w+ [tT] (\w+)\([^\n]*?\)(?: \[clone .+\])?$", nm, re.M):
        if name in selected:
            targets[int(addr, 16)].append(name)
    listing = (folder / "avr-objdump.txt").read_text(encoding="utf-8-sig")
    by_target, forms = Counter(), Counter()
    for op, addr in re.findall(r"\t(r?(?:call|jmp))\t[^;\n]*; 0x([a-f0-9]+) ", listing):
        names = targets.get(int(addr, 16))
        if names:
            forms[op] += 1
            by_target[op.lstrip("r") + " " + "/".join(sorted(names))] += 1
    assert forms["call"] and forms["rcall"]
    (folder / "calls.json").write_text(json.dumps(dict(forms=forms, targets=by_target), indent=2))
    return forms, by_target


def compare(folder, controller):
    before, after = folder / "before", folder / "combined"
    old, previous = calls(before)
    new, current = calls(after)
    assert previous == current, (previous - current, current - previous)
    assert new["rcall"] > old["rcall"]
    verdict = f'RCALL {old["rcall"]} -> {new["rcall"]}'
    if controller:
        verdict += ", protected " + r40.compare_protected(folder, BASE, HEAD)
    print(folder.name, verdict)
    (folder / "checks.txt").write_text(verdict)


def display_test(ide, folder, board, controller):
    # Both ELFs now use the packed font. Obtain the original reference
    # glyphs directly from the pinned portable U8g2 release for the R15 test.
    libs = ide / "portable/sketchbook/libraries"
    clib = libs / "U8g2/src/clib"
    with (clib / "u8g2_fonts.c").open(encoding="latin-1") as stream:
        for line in stream:
            if line.startswith("const uint8_t u8g2_font_haxrcorp4089_tr[935] "):
                break
        raw = bytearray()
        for line in stream:
            raw.extend(ast.literal_eval("b" + line.strip().rstrip(";")))
            if line.rstrip().endswith(";"):
                break
    raw.append(0)  # implicit terminator of the C string
    packed = font.pack(raw)
    assert font.header(packed) == (ROOT / "Cart_Reader/ReaderFont.h").read_text()
    for mode in REVISIONS:
        assert font.read_font(folder / mode, "readerFont") == packed
    (folder / "stock-loader-check.bin").write_bytes(raw)
    (folder / "stock-symbols.txt").write_text(f"0 {len(raw)} t u8g2_font_haxrcorp4089_tr\n")
    cmd = [sys.executable, HERE.parent / "pc136-size-15/check-oled.py", clib, folder,
           "stock", "--reader-bus" if board == "HW3" else "--lcd"]
    if controller:
        cmd.append("--controller")
    sp.run(cmd + ["--packed"], check=True)
    if controller and board == "HW3":
        sp.run(cmd, check=True)
        for test in ["pc136-size-40/registers.py", "pc136-size-39/check-bus.py"]:
            sp.run([sys.executable, HERE.parent / test, libs / "Etherkit_Si5351/src"], check=True)


def measure(ide, board, group):
    controller = group == "usual14"
    opts = {"CONTROLLERTEST"} if controller else set()
    cases = [(group + "-" + mode, survey.USUAL, opts) for mode in REVISIONS]
    folder = survey.OUT / (board + "-" + group)

    def stage(src, name):
        revision = REVISIONS[name.split("-")[-1]]
        for filename in ["CompactLoops.h", "CompactLayout.h"]:
            path = src / filename
            if filename == "CompactLayout.h" and revision == BASE:
                path.unlink(missing_ok=True)
            else:
                path.write_bytes(sp.check_output(["git", "show", revision + ":Cart_Reader/" + filename], cwd=ROOT))

    def inspect(row, elf, tools):
        assert elf.exists() and row["status"] == "fits"
        mode = row["name"].split("-")[-1]
        dest = folder / mode
        dest.mkdir(parents=True)
        row["commit"] = REVISIONS[mode]
        (dest / "size.json").write_text(json.dumps(dict(board=board, commit=row["commit"])))
        shutil.copyfile(elf, dest / "firmware.elf")
        data = (ide.parents[1] / "survey.bin").read_bytes()
        (dest / "linked.bin").write_bytes(data)
        for exe, flags in [("avr-nm", ["-S", "--size-sort", "-C"]), ("avr-objdump", ["-d", "-z", "-C"])]:
            (dest / (exe + ".txt")).write_bytes(sp.check_output([tools / (exe + ".exe"), *flags, elf]))
        symbols = (dest / "avr-nm.txt").read_text(encoding="utf-8-sig")
        assert re.search(r"^\w+ 00000042 [Bb] dumpFolder\s*$", symbols, re.M)
        assert b"_DUMPFAIL\0" in data and b"[DUMPFAIL]" in data
        assert "ReaderBus::" in symbols
        if board == "HW3":
            assert all(token not in symbols for token in (" T __vector_39", " t twi_stop", " b twi_masterBuffer"))
        sp.run([sys.executable, "-X", "utf8", HERE.parent / "dump-failure/check-linked.py", dest], check=True)

    survey.build_profiles(ide, board, cases, stage, inspect)
    display_test(ide, folder, board, controller)
    compare(folder, controller)


def summary():
    lines = ["## PC136 R41", "", "14 systems with FLASH, FLASH8 and FLASH16. Sizes in bytes.",
             "", "| Board | Controller | R40 Flash | R41 Flash | Saved | Free | R40 RAM | R41 RAM |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    checks, errors, baseline = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group, reference in R40[board].items():
            profile = board + "-" + group
            enabled = group == "usual14"
            options = survey.FLASH | ({"CONTROLLERTEST"} if enabled else set())
            rows = {}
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
                rows[mode] = row["flash"], row["ram"]
                if mode == "before":
                    baseline[profile] = {k: row[k] for k in ("commit", "flash", "ram", "sha256", "cores", "extras")}
            if len(rows) != 2:
                continue
            base, base_ram = rows["before"]
            size, ram = rows["combined"]
            saved = base - size
            if rows["before"] != reference:
                errors.append(profile + " R40 reference mismatch")
            if saved <= 0 or ram > base_ram:
                errors.append(profile + " no saving or static RAM growth")
            if board == "HW3" and enabled and saved < 1000:
                errors.append("HW3 controller target missed (less than 1,000 bytes saved)")
            toggle = "on" if enabled else "off"
            lines.append(f"| {board} | {toggle} | {base} | {size} | {saved} | {limit-size} | {base_ram} | {ram} |")
            report = survey.OUT / profile / "checks.txt"
            if report.exists():
                checks.append(profile + " " + report.read_text())
            else:
                errors.append(profile + " checks incomplete")
    (survey.OUT / "baseline.json").write_text(json.dumps(baseline, indent=2))
    text = "\n".join(lines + ["", "Baseline `" + BASE + "`", "", *checks, *errors])
    print(text)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
        print(text, file=f)
    if errors:
        raise SystemExit(1)


if __name__ == "__main__":
    if sys.argv[1] == "source":
        source()
    elif sys.argv[1] == "summary":
        summary()
    else:
        measure(Path(sys.argv[1]), sys.argv[2], sys.argv[3])
