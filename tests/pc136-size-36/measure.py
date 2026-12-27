"""Measure R36 against R35 with all three Flash modules and the usual 14 systems."""
import hashlib
import json
import os
from pathlib import Path
import re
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
CHANGED = ("PackedMessages.h", "FLASH.ino", "Cart_Reader.ino", "Hw3Oled.h", "N64.ino")
GROUPS = ("usual14", "disabled")
R35 = {"HW3": (246932, 5038), "HW5": (243854, 5418)}


def modes(board, group):
    if board == "HW3" and group == "usual14":
        return ["before", "phrases", "chips", "combined"]
    return ["before", "combined"]


def versions(mode):
    # The programmer table needs the new label macros. Intermediate
    # builds show cumulative sizes for this single candidate.
    count = {"before": 0, "phrases": 1, "chips": 2, "combined": len(CHANGED)}[mode]
    for i, name in enumerate(CHANGED):
        yield name, HEAD if i < count else BASE


def check_data(folder):
    # All UI reads and chip label pointers use 16-bit Flash addresses.
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    objects = [(int(addr, 16), int(size, 16), name) for addr, size, name in
               re.findall(r"^(\w+) (\w+) [Tt] (.+)$", nm, re.M)
               if name.endswith(("::encoded", "::edges")) or
               name in ("PackedUi::dictionary", "PackedUi::offsets") or
               name.startswith("identifyCommonFlash(bool)::chip")]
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
    assert guard["status"] == "ok" and not guard["support_changes"]
    check_data(after)
    return "ok"


def measure(ide, board, group):
    cores = survey.USUAL
    opts = set() if group == "disabled" else {"CONTROLLERTEST"}
    cases = [(group + "-" + m, cores, opts) for m in modes(board, group)]
    evidence = survey.OUT / (board + "-" + group)
    tools_output = ide.parents[1]

    def stage(src, name):
        for file, rev in versions(name.rsplit("-", 1)[1]):
            (src / file).write_bytes(sp.check_output(["git", "show", rev + ":Cart_Reader/" + file], cwd=ROOT))

    def inspect(row, elf, tools):
        assert elf.exists()
        # Some HW3 baselines exceed the loader yet still have a complete ELF.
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
        if mode == "combined":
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
        print("R36 protected", board, verdict)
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
            prev = survey.REFERENCE[board]
            baseline = R35[board] if group == "usual14" else (prev["flash"], prev["ram"])
            for mode in modes(board, group):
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
                if group == "disabled" and mode == "before" and row["sha256"] != prev["sha256"]:
                    errors.append(key + " controller-off reference mismatch")
                if mode == "combined":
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
              "Only the disabled control omits CONTROLLERTEST. Savings are cumulative from R35.", *errors]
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
