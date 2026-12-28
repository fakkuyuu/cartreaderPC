"""Rebuild R44 and R45 with the portable linker and the same four profiles."""
from collections import Counter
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
r42 = runpy.run_path(str(HERE.parent / "pc136-size-42/measure.py"))
r40, survey, display_test = r42["r40"], r42["survey"], r42["display_test"]

REQUEST = json.loads((HERE / "request.json").read_text())
CANDIDATE, = REQUEST["candidates"]
BASE, HEAD = REQUEST["base"], CANDIDATE["head"]
REVISIONS = {"before": BASE, "combined": HEAD}
R44 = {
    "HW3": {"usual14": (236642, 4879), "disabled": (234294, 4715)},
    "HW5": {"usual14": (227870, 5207), "disabled": (225518, 5041)},
}


SIGNATURE = r'((?:static )?(?:unsigned (?:long|char|int)|\w+) (\w+)\([\w ,*&()\[\]]*\)) '
FLAG = r'(?:no-[a-z0-9-]+|ira-algorithm=priority|ira-region=all|tree-tail-merge)'
OPTION = re.compile(SIGNATURE + r'__attribute__\(\(optimize\("(' + FLAG + r'(?:,' + FLAG + r')*)"\)\)\);')
PLACEMENT = re.compile(SIGNATURE + r'PC136_(?:LOW|NEAR)\(\w+\);')


def changed_functions(before, after):
    start = after.index("// R45.")
    end = after.index("#undef PC136_LOW")
    existing = (after[:start] + after[end:]).splitlines()
    assert len(existing) == len(before.splitlines())
    names = set()
    for old, new in zip(before.splitlines(), existing):
        if old == new:
            continue
        # The signature and all previous options must survive in order.
        a, b = OPTION.fullmatch(old), OPTION.fullmatch(new)
        assert a and b and a[1] == b[1] and b[3].startswith(a[3] + ","), (old, new)
        names.add(b[2])
    for line in after[start:end].splitlines():
        if not line or line.startswith("//"):
            continue
        match = OPTION.fullmatch(line) or PLACEMENT.fullmatch(line)
        assert match, line
        names.add(match[2])
    # The existing placements are also checked on the reference ELF.
    old_layout = r42["declarations"](before)
    new_layout = r42["declarations"](after)
    assert old_layout.items() < new_layout.items()
    assert set(new_layout).difference(old_layout) <= names
    return sorted(names)


def source():
    names = changed_functions(*map(r42["read_layout"], (BASE, HEAD)))
    assert names == CANDIDATE["functions"] and len(names) == 171


def function_sizes(folder):
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    sizes = Counter()
    for size, name in re.findall(r"^\w+ (\w+) [tT] (\w+)\(.*\)(?: \[clone .+\])?$", nm, re.M):
        if name in CANDIDATE["functions"]:
            sizes[name] += int(size, 16)
    return sizes


def compare(folder, controller):
    before, after = folder / "before", folder / "combined"
    original = r42["declarations"](r42["read_layout"](BASE))
    selected = r42["declarations"](r42["read_layout"](HEAD))
    # Check R44 low addresses first. Compare both images over the larger
    # R45 target set, enforcing the new low placements only on the candidate.
    r42["calls"](before, original, True)
    _, previous, stubs = r42["calls"](before, selected, False)
    _, current, remaining = r42["calls"](after, selected, True)
    assert previous == current, (previous - current, current - previous)
    old, new = function_sizes(before), function_sizes(after)
    rows = {name: [old[name], new[name]] for name in CANDIDATE["functions"]}
    (folder / "functions.json").write_text(json.dumps(rows, indent=2))
    assert old.keys() == new.keys() and sum(new.values()) < sum(old.values())
    verdict = (f'{len(old)} tuned symbols, {sum(old.values())} -> {sum(new.values())} bytes, '
               f'call counts matched, trampoline bytes {stubs} -> {remaining}')
    if controller:
        verdict += ", protected " + r40.compare_protected(folder, BASE, HEAD)
    print(folder.name, verdict)
    (folder / "checks.txt").write_text(verdict)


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
    lines = ["## PC136 R45", "", "14 systems with FLASH, FLASH8 and FLASH16. Sizes in bytes.",
             "", "| Board | Controller | R44 Flash | R45 Flash | Saved | Free | R44 RAM | R45 RAM |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    checks, errors, baseline = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group, reference in R44[board].items():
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
                errors.append(profile + " R44 reference mismatch")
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
