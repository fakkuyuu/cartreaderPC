"""Compare the N64 controller tester against the exact R34 firmware on each board."""
import hashlib
import json
import os
from pathlib import Path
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
CHANGED = ("Cart_Reader.ino", "Hw3Oled.h", "N64.ino")
GROUPS = ("usual14", "all45", "all45-options", "disabled")
# Stock profiles from the all-core survey, run 51963322807. The two full
# profiles overflow physical Flash. Their map totals are diagnostic only.
BASELINES = {
    "HW3": {"usual14": (255552, 5391), "all45": (329274, 6670), "all45-options": (333012, 6802)},
    "HW5": {"usual14": (249704, 5536), "all45": (323350, 6815), "all45-options": (327448, 6947)},
}


def modes(board, group):
    if group == "disabled":
        return ["combined"]
    if board == "HW3" and group == "usual14":
        return ["before", "oled", "controller", "combined"]
    return ["before", "combined"]


def versions(mode):
    for name in CHANGED:
        use = mode == "combined" or (mode == ("controller" if name == "N64.ino" else "oled"))
        yield name, HEAD if use else BASE


def compare_protected(folder):
    before, after = folder / "before", folder / "combined"
    sp.run([sys.executable, LINKED, before, after, "fast14", "--nes"], check=True)
    guard = json.loads((after / "protected-comparison.json").read_text())
    assert guard["baseline"] == BASE and guard["head"] == HEAD
    assert guard["compared_support_function_count"] == 11 and guard["compared_pc_function_count"] >= 24
    assert guard["compared_kernel_count"] == (18 if "HW3" in folder.name else 0)
    assert not guard["kernel_changes"] and not guard["pc_changes"]
    if guard["status"] == "ok":
        return "ok"

    # As in R33/R34, a change in static RAM may move the 512-byte buffer.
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
    full = group.startswith("all")
    cores = set(survey.CORES) if full else survey.USUAL
    opts = set() if group == "disabled" else {"CONTROLLERTEST"}
    if group == "all45-options":
        opts |= survey.OPTIONS
    cases = [(group + "-" + m, cores, opts) for m in modes(board, group)]
    evidence = survey.OUT / (board + "-" + group)
    tools_output = ide.parents[1]

    def stage(src, name):
        for file, rev in versions(name.rsplit("-", 1)[1]):
            (src / file).write_bytes(sp.check_output(["git", "show", rev + ":Cart_Reader/" + file], cwd=ROOT))

    def inspect(row, elf, tools):
        if full or not elf.exists():
            return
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
        print("R35 protected", board, verdict)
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
            baseline = BASELINES[board].get(group, (prev["flash"], prev["ram"]))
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
                if group == "disabled":
                    if not all(row.get(k) == v for k, v in prev.items()):
                        errors.append(key + " changed with controller disabled")
                elif mode == "combined" and (saved <= 0 or ram > baseline[1]):
                    errors.append(key + " no saving or static RAM growth")
            if group == "usual14":
                check = survey.OUT / (board + "-" + group) / "checks.txt"
                if not check.exists():
                    errors.append(board + " protected checks incomplete")
                else:
                    table.append(f"| {board} | protected | {check.read_text()} | | | | | |")
    table += ["", "All builds include FLASH, FLASH8 and FLASH16. Map sizes are estimates for oversized images.",
              "Savings alone do not establish that an image fits the loader.", *errors]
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
