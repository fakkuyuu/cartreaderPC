"""Survey R34 with the stock toolchain. Only edit the staged copy of Config.h."""
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "pc136-size-18"))
from sweep import ADDONS, CONFIG, CORES, EXTRA, USUAL, configure

OUT = Path("survey-data")
LIMITS = {"HW3": 245760, "HW5": 253952}
OPTIONS = {"CONFIG", "VSELECT", "RTC"}
FLASH = {"FLASH", "FLASH8", "FLASH16"}
REFERENCE = {r["key"].split("-")[1]: r["both"] for r in
             json.loads((HERE.parent / "pc136-size-34/programmers.json").read_text())}


def profiles():
    # All rows retain the three Flash options. CPS3 requires both widths.
    full = set(CORES)
    yield "usual14", USUAL, set()
    yield "all45", full, set()
    yield "all45-controller", full, {"CONTROLLERTEST"}
    yield "all45-options", full, OPTIONS | {"CONTROLLERTEST"}
    for opt in ["CONTROLLERTEST", *sorted(OPTIONS)]:
        yield "add-" + opt, USUAL, {opt}
    for name in sorted(full - USUAL):
        yield "add-" + name, USUAL | {name}, set()
    for name in sorted(USUAL):
        removed = {name}
        if name == "SNES":
            removed |= ADDONS & USUAL
        yield "omit-" + "+".join(sorted(removed)), USUAL - removed, set()


def config(board, cores, opts):
    active = cores | FLASH | opts
    assert not (cores & ADDONS) or "SNES" in cores
    assert "CONTROLLERTEST" not in opts or "N64" in cores
    result = configure(dict(board=board, systems=sorted(active), flash=True), CONFIG)
    for opt in sorted(OPTIONS & opts):
        flag = "#define ENABLE_" + opt
        assert result.count("//" + flag + "\n") == 1
        result = result.replace("//" + flag + "\n", flag + "\n")
    enabled = set(re.findall(r"^#define ENABLE_(\w+)", result, re.M))
    assert enabled & (set(CORES) | EXTRA | OPTIONS) == active
    assert re.findall(r"^#define (HW\d)\b", result, re.M) == [board]
    assert not enabled & {"UPDATER", "3V3FIX"}
    return result.replace("\n", "\r\n").encode()


def sizes(elf, linkmap, tools):
    # ld can still report section sizes when the full image exceeds physical Flash.
    if elf.exists():
        listing = sp.check_output([tools / "avr-size.exe", "-A", elf], text=True)
        sections = {k: int(n) for k, n in re.findall(r"^\s*(\.\w+)\s+(\d+)", listing, re.M)}
        origin = "ELF"
    elif linkmap.exists():
        listing = linkmap.read_text(errors="replace")
        sections = {k: int(n, 16) for k, n in re.findall(
            r"^(\.\w+)[ \t]+0x[\da-fA-F]+[ \t]+0x([\da-fA-F]+)", listing, re.M)}
        origin = "map"
    else:
        return {}
    if not {".text", ".data", ".bss"} <= sections.keys() or not sections[".text"]:
        return {}
    return dict(source=origin, flash=sections[".text"] + sections[".data"],
                ram=sections[".data"] + sections[".bss"] + sections.get(".noinit", 0))


def symbols(elf, tools):
    raw = sp.check_output([tools / "avr-nm.exe", "-S", "-C", "--size-sort", elf])
    # Exclude local assembler labels and data from function rankings.
    return {name: int(n, 16) for n, name in re.findall(
        r"^\w+ (\w+) [Tt] ([^\r\n]+)", raw.decode(errors="replace"), re.M)
        if not name.startswith(".") and int(n, 16) >= 128 and ("(" in name or name.isidentifier())}


def run(ide, board, shard):
    build_profiles(ide, board, list(profiles())[shard::6])


def build_profiles(ide, board, cases, stage=None, inspect=None):
    """Allow a paired survey to swap staged sources and inspect each ELF before cleanup."""
    root = ide.parents[1]
    build = root / "build"
    src = ide / "portable/sketchbook/Cart_Reader"
    tools = ide / "hardware/tools/avr/bin"
    assert (src / "Config.h").read_text() == CONFIG
    assert src.resolve() != (HERE.parents[1] / "Cart_Reader").resolve()
    OUT.mkdir(exist_ok=True)
    build.mkdir()
    elf = build / "Cart_Reader.ino.elf"
    linkmap = OUT.resolve() / "link.map"
    assert " " not in str(linkmap)
    platform = ide / "hardware/arduino/avr/platform.local.txt"
    lines = platform.read_text().splitlines()
    link, = [x for x in lines if x.startswith("compiler.c.elf.extra_flags=")]
    cmd = [ide / "arduino-builder.exe", "-compile", "-hardware", ide / "hardware",
           "-tools", ide / "tools-builder", "-tools", ide / "hardware/tools/avr",
           "-built-in-libraries", ide / "libraries", "-libraries", src.parent / "libraries",
           "-fqbn", "arduino:avr:mega:cpu=atmega2560", "-build-path", build,
           "-prefs", link + " -Wl,-Map=" + linkmap.as_posix(), src / "Cart_Reader.ino"]
    for name, cores, opts in cases:
        if stage:
            stage(src, name)
        key = board + "-" + name
        (src / "Config.h").write_bytes(config(board, cores, opts))
        if (build / "sketch").exists():
            shutil.rmtree(build / "sketch")
        for attempt in range(2):
            elf.unlink(missing_ok=True)
            linkmap.unlink(missing_ok=True)
            result = sp.run(cmd, stdout=sp.PIPE, stderr=sp.STDOUT, timeout=300)
            if not result.returncode or attempt or b"runtime: unknown pc" not in result.stdout:
                break
            shutil.rmtree(build)
            build.mkdir()
        log = result.stdout.decode(errors="replace")
        row = dict(board=board, name=name, cores=sorted(cores), extras=sorted(opts | FLASH),
                   **sizes(elf, linkmap, tools))
        if result.returncode or not elf.exists():
            overflow = re.search(r"overflowed by|will not fit in region|outside region|sketch too big|"
                                 r"exceeds available space", log, re.I)
            row["status"] = "overflow" if overflow and "flash" in row else "build-error"
            errors = [s.strip() for s in log.splitlines()
                      if re.search(r"error:|undefined reference|overflowed by|will not fit|relocation truncated|multiple definition", s, re.I)]
            row["diagnostic"] = (errors or [log[-500:]])[:8]
            (OUT / (key + ".log")).write_text(log, encoding="utf-8")
        else:
            assert row["source"] == "ELF"
            image = root / "survey.bin"
            sp.run([tools / "avr-objcopy.exe", "-O", "binary", "-j", ".text", "-j", ".data", elf, image], check=True)
            data = image.read_bytes()
            assert len(data) >= row["flash"]
            row.update(flash=len(data), sha256=hashlib.sha256(data).hexdigest(), symbols=symbols(elf, tools))
            row["status"] = "fits" if len(data) <= LIMITS[board] and row["ram"] <= 8192 else "overflow"
        if inspect:
            inspect(row, elf, tools)
        if linkmap.exists() and name.startswith("all"):
            shutil.copyfile(linkmap, OUT / (key + ".map"))
        linkmap.unlink(missing_ok=True)
        print(key, row["status"], row.get("flash"), row.get("ram"), flush=True)
        (OUT / (key + ".json")).write_text(json.dumps(row, indent=2))


def summarize():
    rows = [json.loads(p.read_text()) for p in sorted(OUT.glob("*.json"))]
    expected = list(profiles())
    report = ["# PC136 R34 全機種の容量調査", "",
              "基準は14機種とFLASH・FLASH8・FLASH16。全行で3種のFlashを有効にしています。",
              "all45-controller はN64コントローラー試験付き、all45-options はさらにCONFIG、RTC、VSELECT付きです。",
              "add は基準への追加、omit は基準からの除外です。各差分には共有処理の影響があるため合算できません。",
              "単位はB。map はリンク失敗時の参考値です。fits は静的な容量判定で、スタックや実機動作は未検証です。"]
    issues = []
    for board, limit in LIMITS.items():
        index = {r["name"]: r for r in rows if r["board"] == board}
        ref = REFERENCE[board]
        base = index.get("usual14", {})
        if not all(base.get(k) == v for k, v in ref.items()):
            issues.append(board + " R34 reference mismatch")
        report.extend(["", f"## {board}（上限 {limit:,} B）", "",
                       "| 構成 | 機種数 | Flash | 基準比 | 空き（負は超過） | 静的RAM | 出典 | 判定 |",
                       "|---|---:|---:|---:|---:|---:|---|---|"])
        for name, cores, opts in expected:
            row = index.get(name, {})
            status = row.get("status", "missing")
            if status in ("missing", "build-error"):
                issues.append(f"{board} {name} {status}")
            if row:
                assert row["cores"] == sorted(cores) and row["extras"] == sorted(opts | FLASH)
            flash = row.get("flash")
            values = f"{flash:,} | {flash-ref['flash']:+,} | {limit-flash:+,}" if flash else "— | — | —"
            report.append(f"| {name} | {len(cores)} | {values} | {row.get('ram', '—')} | {row.get('source', '—')} | {status} |")
            print(board, name, status, flash, row.get("ram"), row.get("diagnostic", [])[:1])
        # Rank only functions present in every successful linked profile.
        linked = [r["symbols"] for r in index.values() if r.get("symbols")]
        if linked:
            common = set.intersection(*(set(table) for table in linked))
            largest = sorted(((min(t[n] for t in linked), n) for n in common), reverse=True)
            report.extend(["", f"### ELF取得済み{len(linked)}構成に共通する大きな関数（最小サイズ）", ""])
            report.extend(f"- {n:,} B　`{func}`" for n, func in largest[:12])
    if issues:
        report += ["", "## 要確認", "", *["- " + x for x in issues]]
    content = "\n".join(report) + "\n"
    Path("survey.md").write_text(content, encoding="utf-8")
    Path("survey.json").write_text(json.dumps(rows, indent=2))
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
        f.write(content)
    if issues or len(rows) != len(expected) * len(LIMITS):
        raise SystemExit("Check the report for missing profiles and non-capacity build errors")


if __name__ == "__main__":
    if sys.argv[1] == "summary":
        summarize()
    else:
        run(Path(sys.argv[1]), sys.argv[2], int(sys.argv[3]))
