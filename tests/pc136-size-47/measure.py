"""Rebuild R46 and R47 with the portable linker and the same four profiles."""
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
R46 = {
    "HW3": {"usual14": (235284, 4879), "disabled": (232984, 4715)},
    "HW5": {"usual14": (226638, 5207), "disabled": (224322, 5041)},
}


FILES = ("NES.ino", "MD.ino")
FUNCTIONS = sorted([
    "dispatchPrg_NES", "readCHR", "forEachNesBank", "mdMenu", "openReproWrite_MD",
    "transferCfiFileR6_MD", "storeCurrentFileSize", "fixedDelayMs",
])
LOOP = re.compile(r"^( +)forEachNesBank\(banks, \[\]\(size_t i\) \{(.*?^\1)\}\);", re.M | re.S)


def read_tab(rev, name):
    return sp.check_output(["git", "show", rev + ":Cart_Reader/" + name], cwd=ROOT, text=True)


def source():
    assert CANDIDATE["functions"] == FUNCTIONS
    assert r42["read_layout"](BASE) == r42["read_layout"](HEAD)
    # Re-expand each callback in place, including its original mapper body.
    # Only the loop header and closing delimiter may change.
    nes = read_tab(HEAD, "NES.ino")
    start = nes.index("// R47. Share only")
    end = nes.index("// Keep file lifecycle", start)
    helper = nes[start:end]
    assert helper[helper.index("static void "):].strip() == (
        "static void __attribute__((noinline,noclone)) forEachNesBank(uint16_t count, void (*visit)(size_t)) {\n"
        "  for (size_t i = 0; i < count; ++i) visit(i);\n}")
    nes = nes[:start] + nes[end:]
    assert len(LOOP.findall(nes.split("void readCHR(bool readrom) {")[0])) == 14
    nes, count = LOOP.subn(r"\1for (size_t i = 0; i < banks; i++) {\2}", nes)
    assert count == 16
    before = read_tab(BASE, "NES.ino")
    for ms in (200, 500):
        assert before.count(f"delay({ms});") == 2
        before = before.replace(f"delay({ms});", f"fixedDelayMs<{ms}>();")
    assert before == nes
    md = read_tab(BASE, "MD.ino")
    assert md.count("fileSize = myFile.fileSize();") == 2 and md.count("delay(1000);") == 3
    md = md.replace("delay(1000);", "fixedDelayMs<1000>();")
    assert md.replace("fileSize = myFile.fileSize();", "storeCurrentFileSize();") == read_tab(HEAD, "MD.ino")


def function_sizes(folder):
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    sizes = Counter()
    callbacks = Counter()
    for size, symbol in re.findall(r"^\w+ (\w+) [tT] (.+)$", nm, re.M):
        name = symbol.split("(")[0]
        if name.startswith("void fixedDelayMs<"):
            name = "fixedDelayMs"
        if name not in FUNCTIONS or ")::__c" in symbol or ")::encoded" in symbol:
            continue
        if "::{lambda" in symbol:
            callbacks[name] += 1
        elif ")::" in symbol:
            continue
        sizes[name] += int(size, 16)
    return sizes, callbacks


def compare(folder, controller):
    before, after = folder / "before", folder / "combined"
    selected = r42["declarations"](r42["read_layout"](BASE))
    _, previous, stubs = r42["calls"](before, selected, True)
    _, current, remaining = r42["calls"](after, selected, True)
    assert previous == current, (previous - current, current - previous)
    old, original_callbacks = function_sizes(before)
    new, callbacks = function_sizes(after)
    assert not original_callbacks
    assert callbacks == {"dispatchPrg_NES": 14, "readCHR": 2}, callbacks
    assert old.keys() == set(FUNCTIONS) - {"forEachNesBank"}
    assert new.keys() == set(FUNCTIONS)
    rows = {name: [old[name], new[name]] for name in FUNCTIONS}
    (folder / "functions.json").write_text(json.dumps(rows, indent=2))
    assert sum(new.values()) < sum(old.values())
    verdict = (f'{len(new)} functions plus 16 bank callbacks, {sum(old.values())} -> {sum(new.values())} bytes, '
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
        for filename in FILES:
            path = "Cart_Reader/" + filename
            (src / filename).write_bytes(sp.check_output(["git", "show", revision + ":" + path], cwd=ROOT))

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
    lines = ["## PC136 R47", "", "14 systems with FLASH, FLASH8 and FLASH16. Sizes in bytes.",
             "", "| Board | Controller | R46 Flash | R47 Flash | Saved | Free | R46 RAM | R47 RAM |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    checks, errors, baseline = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group, reference in R46[board].items():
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
                errors.append(profile + " R46 reference mismatch")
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
