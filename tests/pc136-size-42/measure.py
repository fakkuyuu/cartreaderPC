"""Rebuild R41 and R42 with the portable linker and the same four profiles."""
from collections import Counter, defaultdict
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import struct
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(HERE.parent / "pc136-size-40"))
import measure as r40
from measure import survey

REQUEST = json.loads((HERE / "request.json").read_text())
CANDIDATE, = REQUEST["candidates"]
BASE, HEAD = REQUEST["base"], CANDIDATE["head"]
REVISIONS = {"before": BASE, "combined": HEAD}
R41 = {
    "HW3": {"usual14": (239868, 4879), "disabled": (237398, 4715)},
    "HW5": {"usual14": (231002, 5207), "disabled": (228552, 5041)},
}


def declarations(layout):
    names = {}
    namespace = ""
    for line in layout.splitlines():
        if line == "namespace PackedUi {":
            namespace = "PackedUi::"
        elif line.startswith("}"):
            namespace = ""
        match = re.search(r"\b(\w+)\([^;]*\) PC136_(NEAR|LOW)\((\w+)\);$", line)
        if match:
            name, section, group = match.groups()
            key = namespace + name
        else:
            match = re.fullmatch(r"template PC136_(NEAR|LOW)\((\w+)\) [\w ]+ (\w+<[^>]+>)\([^)]*\);", line)
            if not match:
                continue
            section, group, key = match.groups()
        if key in names:
            assert names[key] == (section, group) and key == "send_GBM"
        names[key] = section, group
    return names


def read_layout(rev):
    return sp.check_output(["git", "show", rev + ":Cart_Reader/CompactLayout.h"], cwd=ROOT, text=True)


def source():
    old, new = read_layout(BASE), read_layout(HEAD)
    before, after = declarations(old), declarations(new)
    assert set(before) <= set(after) and len(after) == 274
    assert len(set(after.values())) == 27
    assert [key for key, loc in after.items() if before.get(key) != loc] == CANDIDATE["functions"]
    assert old[old.index("#if"):old.index("#define")].strip() == new[new.index("#if"):new.index("// R42.")].strip()
    assert new.count("{") == new.count("}") == 1 and "namespace PackedUi {" in new
    assert new.count("__attribute__") == 2
    for macro, section in (("LOW", "lowtext"), ("NEAR", "text")):
        assert f'#define PC136_{macro}(group) __attribute__((section(".{section}.pc136." #group)))' in new
        assert f"#undef PC136_{macro}" in new


def trampoline_bounds(elf):
    # --size-sort can omit zero-sized labels sharing a function address.
    # Read both linker symbols directly from the unfiltered ELF symbol table.
    data, sections, _ = runpy.run_path(str(r40.LINKED))["elf_sections"](elf)
    bounds = {}
    for table in sections:
        if table[1] != 2:  # SHT_SYMTAB
            continue
        strings = sections[table[6]]
        for offset in range(table[4], table[4] + table[5], table[9]):
            name, address = struct.unpack_from("<II", data, offset)
            pos = strings[4] + name
            if data.startswith(b"__trampolines_", pos):
                key = data[pos:data.index(b"\0", pos)]
                assert key not in bounds
                bounds[key] = address
    return bounds[b"__trampolines_start"], bounds[b"__trampolines_end"]


def calls(folder, selected, candidate):
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")

    start, end = trampoline_bounds(folder / "firmware.elf")
    assert start < end and (end - start) % 4 == 0
    targets = defaultdict(list)
    low = set()
    for a, n, symbol in re.findall(r"^(\w+) (\w+) [tT] (.+)$", nm, re.M):
        if not re.fullmatch(r".+\(.*\)(?: \[clone .+\])?", symbol):
            continue
        name = symbol.split("(")[0]
        if "<" in name:
            name = re.sub(r"^(?:unsigned long|unsigned int|int|void) ", "", name)
            name = name.replace("unsigned int,", "word,").replace("<100u>", "<100>")
        if name in selected:
            addr = int(a, 16)
            targets[addr].append(name)
            if candidate and selected[name][0] == "LOW":
                assert end <= addr < addr + int(n, 16) <= 0x20000, symbol
                low.add(name)
    if candidate:
        assert {"readCHR", "gbxMenu", "readROM_MSX", "flashromMenu8", "flashromMenu16"} <= low

    # Normalize CALL/RCALL and JMP/RJMP per target, including all folded
    # aliases. Exclude only the linker's own trampolines from the call graph.
    listing = (folder / "avr-objdump.txt").read_text(encoding="utf-8-sig")
    by_target, forms = Counter(), Counter()
    pattern = r"^\s*([a-f0-9]+):[^\n]*?\t(r?(?:call|jmp))\t[^;\n]*; 0x([a-f0-9]+) "
    for pc, op, addr in re.findall(pattern, listing, re.M):
        if start <= int(pc, 16) < end:
            continue
        names = targets.get(int(addr, 16))
        if names:
            forms[op] += 1
            by_target[op.lstrip("r") + " " + "/".join(sorted(names))] += 1
    assert forms["call"] and forms["rcall"]
    report = dict(forms=forms, targets=by_target, trampoline_bytes=end-start, low=sorted(low))
    (folder / "calls.json").write_text(json.dumps(report, indent=2))
    return forms, by_target, end-start


def compare(folder, controller):
    selected = declarations(read_layout(HEAD))
    old, previous, stubs = calls(folder / "before", selected, False)
    new, current, remaining = calls(folder / "combined", selected, True)
    assert previous == current, (previous - current, current - previous)
    assert new["rcall"] > old["rcall"] and remaining < stubs
    verdict = f'RCALL {old["rcall"]} -> {new["rcall"]}, trampoline bytes {stubs} -> {remaining}'
    if controller:
        verdict += ", protected " + r40.compare_protected(folder, BASE, HEAD)
    print(folder.name, verdict)
    (folder / "checks.txt").write_text(verdict)


# Both rounds stage the same two profiles with the same reference font.
display_test = runpy.run_path(str(HERE.parent / "pc136-size-41/measure.py"))["display_test"]


def measure(ide, board, group):
    controller = group == "usual14"
    opts = {"CONTROLLERTEST"} if controller else set()
    cases = [(group + "-" + mode, survey.USUAL, opts) for mode in REVISIONS]
    folder = survey.OUT / (board + "-" + group)

    def stage(src, name):
        revision = REVISIONS[name.split("-")[-1]]
        path = "Cart_Reader/CompactLayout.h"
        (src / "CompactLayout.h").write_bytes(sp.check_output(["git", "show", revision + ":" + path], cwd=ROOT))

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
    lines = ["## PC136 R42", "", "14 systems with FLASH, FLASH8 and FLASH16. Sizes in bytes.",
             "", "| Board | Controller | R41 Flash | R42 Flash | Saved | Free | R41 RAM | R42 RAM |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    checks, errors, baseline = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group, reference in R41[board].items():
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
                errors.append(profile + " R41 reference mismatch")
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
