"""Rebuild R47 and R48 with the portable linker and the same four profiles."""
from collections import Counter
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
r42 = runpy.run_path(str(HERE.parent / "pc136-size-42/measure.py"))
r40, survey, display_test = r42["r40"], r42["survey"], r42["display_test"]

REQUEST = json.loads((HERE / "request.json").read_text())
CANDIDATE, = REQUEST["candidates"]
BASE, HEAD = REQUEST["base"], CANDIDATE["head"]
REVISIONS = {"before": BASE, "combined": HEAD}
R47 = {
    "HW3": {"usual14": (235084, 4879), "disabled": (232784, 4715)},
    "HW5": {"usual14": (226438, 5207), "disabled": (224122, 5041)},
}


FILES = ("CompactLayout.h", "PackedMessages.h", "MessagePages.h")
FUNCTIONS = sorted("PackedUi::" + name for name in [
    "lookup", "findKey", "select", "advance", "streamBits", "streamByte", "stream",
    "readSymbol", "locate", "emitMessage", "packedMessage", "print_Msg", "println_Msg",
    "print_Error", "print_FatalError", "printLineAndRefresh", "printAndRefresh",
    "clearAndPrintFlashLine", "pcPrintFlash", "pcPrintlnFlash",
])


def source():
    assert CANDIDATE["functions"] == FUNCTIONS
    assert set(sp.check_output(["git", "diff", "--name-only", BASE, HEAD], cwd=ROOT,
                               text=True).splitlines()) == {"Cart_Reader/" + f for f in FILES}
    old, new = (r42["read_layout"](rev) for rev in (BASE, HEAD))
    # Only duplicate the three existing placement attributes for the two ID overloads.
    begin = old.index("static void println_Msg(const PackedMessage*")
    decl = old[begin:old.index("}  // namespace PackedUi", begin)]
    extra = "".join(decl.replace("const PackedMessage*", bank) for bank in ("First", "Second"))
    assert extra in new
    stripped = new[:new.index("// R48.")] + new[new.index("namespace PackedUi {"):]
    stripped = stripped.replace("enum class First : uint8_t;\nenum class Second : uint8_t;\n", "")
    assert stripped.replace(extra, "") == old
    assert '#define PC136_UI_PAGES\nnamespace PackedUi {' in new


def catalog(board):
    text = (ROOT / "Cart_Reader/MessagePages.h").read_text(encoding="utf-8")
    text = re.sub(r"#ifdef HW3\n(.*?)#else\n(.*?)#endif", lambda m: m[1 if board == "HW3" else 2],
                  text, flags=re.S)
    rows = {}
    for page, body in re.findall(r"#define UI_PAGE_(\d+)\(X\) (.*?)\n\n", text, re.S):
        values = [json.loads(x) for x in re.findall(r'X\((".*")\)', body)]
        assert values == sorted(values) and 0 < len(values) <= 16
        rows[int(page)] = values
    assert set(rows) == set(range(32))
    return rows


def messages(before, after, board):
    # Decode the actual linked data independently of the C++ encoder. Compare
    # every bit stream, including the 24 separately addressed chip labels.
    def objects(path):
        nm = (path / "avr-nm.txt").read_text(encoding="utf-8-sig")
        data = (path / "linked.bin").read_bytes()
        assert not re.search(r" [BbDd] .*::(?:encoded|edges|dictionary|offsets|pages|page\d+|keys)$", nm, re.M)
        assert not re.search(r" [Tt] PackedUi::(?:keys|codes|text\d+|tokens\d+)$", nm, re.M)
        items = {}
        singles = []
        for a, n, name in re.findall(r"^(\w+) (\w+) [Tt] (.+)$", nm, re.M):
            if name.endswith("::edges"):
                name = "edges"
            elif not (name.endswith("::encoded") or re.fullmatch(
                    r"PackedUi::(?:dictionary|offsets|pages|page\d+)|identifyCommonFlash\(bool\)::chip[0-9A-F]{4}", name)):
                continue
            addr, size = int(a, 16), int(n, 16)
            assert 0 < addr < addr + size <= 65536
            raw = data[addr:addr+size]
            if name.endswith("::encoded"):
                singles.append(raw)
            else:
                assert name not in items
                items[name] = (addr, raw)
        return items, singles

    old, labels = objects(before)
    new, fallback = objects(after)
    assert len(old) == 27 and len(new) == 60 and not fallback
    assert all(new[k][1] == v[1] for k, v in old.items())
    edges, dictionary, offsets = [old[k][1] for k in ("edges", "PackedUi::dictionary", "PackedUi::offsets")]
    assert len(edges) == 252 and len(offsets) == 32

    def decode(data, count):
        bits = iter((b >> i) & 1 for b in data for i in range(8))
        result = []
        for _ in range(count):
            value = bytearray()
            while True:
                node = 0
                while node < 128:
                    node = edges[2 * node + next(bits)]
                code = node & 127
                if code >= 32:
                    value.append(code)
                elif code:
                    value.extend(dictionary[offsets[code-1]:offsets[code]-1])
                if code <= 4:
                    break
            result.append(value.decode("ascii"))
        padding = list(bits)
        assert len(padding) < 8 and not any(padding)
        return result

    original = {decode(label, 1)[0] for label in labels}
    expected = 497 if board == "HW3" else 483
    assert len(original) == expected and len(labels) == expected + 1
    pointers = struct.unpack("<32H", new["PackedUi::pages"][1])
    decoded = []
    for i, values in catalog(board).items():
        start, raw = new["PackedUi::page" + str(i)]
        assert start == pointers[i]
        assert decode(raw, len(values)) == values
        decoded.extend(values)
    assert len(decoded) == expected and set(decoded) == original
    return expected


def compare(folder, controller):
    before, after = folder / "before", folder / "combined"
    board = folder.name.split("-")[0]
    count = messages(before, after, board)
    selected = r42["declarations"](r42["read_layout"](BASE))
    _, previous, stubs = r42["calls"](before, selected, True)
    _, current, remaining = r42["calls"](after, selected, True)
    # Splitting the two banks adds distinct wrapper bodies and separates
    # some formerly shared call sites. Pin the exact per-target deltas.
    extra = Counter({"call PackedUi::print_Msg": 3, "call PackedUi::printLineAndRefresh": 2,
                     "call PackedUi::println_Msg": 2 if board == "HW3" else 3})
    assert previous + extra == current, (previous - current, current - previous)
    verdict = (f"{count} unique labels, all pages matched, call deltas matched, "
               f"trampoline bytes {stubs} -> {remaining}")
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
            if filename == "MessagePages.h" and revision == BASE:
                (src / filename).unlink(missing_ok=True)
                continue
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
    lines = ["## PC136 R48", "", "14 systems with FLASH, FLASH8 and FLASH16. Sizes in bytes.",
             "", "| Board | Controller | R47 Flash | R48 Flash | Saved | Free | R47 RAM | R48 RAM |",
             "|---|---|---:|---:|---:|---:|---:|---:|"]
    checks, errors, baseline = [], [], {}
    for board, limit in survey.LIMITS.items():
        for group, reference in R47[board].items():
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
                errors.append(profile + " R47 reference mismatch")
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
