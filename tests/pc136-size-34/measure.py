"""Build R34 on the stock PC136 portable flags before pinning the new image hashes."""

import hashlib
import json
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import sys
from changes import BASE, FILES, GROUPS, rewrite, source

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "pc136-size-33"))
from profiles import rows as profiles, configure, CONFIG

ide = Path(sys.argv[1])
shard, total = map(int, sys.argv[2:4])
tools = ide / "hardware/tools/avr/bin"
root = ide.parents[1]
build = root / "build"
output = root / "results"
book = ide / "portable/sketchbook"
src = book / "Cart_Reader"
build.mkdir()
output.mkdir()
base = {name: source(BASE, name) for name in FILES}
pinned = json.loads((HERE / "request.json").read_text())["candidates"][0]["head"]
results = []
ref = {r["key"]: r["both"] for r in json.loads((HERE.parent / "pc136-size-33/measurements.json").read_text())}
ref.update({r["key"]: r["both"] for r in json.loads((HERE.parent / "pc136-size-33/programmers.json").read_text())})
cmd = [
    ide / "arduino-builder.exe",
    "-compile",
    "-hardware",
    ide / "hardware",
    "-tools",
    ide / "tools-builder",
    "-tools",
    ide / "hardware/tools/avr",
    "-built-in-libraries",
    ide / "libraries",
    "-libraries",
    book / "libraries",
    "-fqbn",
    "arduino:avr:mega:cpu=atmega2560",
    "-build-path",
    build,
    src / "Cart_Reader.ino",
]
elf = build / "Cart_Reader.ino.elf"


def compile_one(row, mode, detail):
    for name, data in base.items():
        path = src / name
        edited = rewrite(name, data, mode)
        if path.read_bytes() != edited:
            path.write_bytes(edited)
    (src / "Config.h").write_bytes(configure(row, CONFIG).replace("\n", "\r\n").encode())
    if (build / "sketch").exists():
        shutil.rmtree(build / "sketch")
    elf.unlink(missing_ok=True)
    for attempt in range(2):
        proc = sp.run(cmd, stdout=sp.PIPE, stderr=sp.STDOUT, timeout=300)
        if not proc.returncode and elf.exists():
            break
        if attempt or b"runtime: unknown pc" not in proc.stdout:
            raise RuntimeError(proc.stdout.decode(errors="replace")[-2000:])
        shutil.rmtree(build)
        build.mkdir()
    raw = sp.check_output([tools / "avr-size.exe", "-A", elf], text=True)
    sections = {k: int(n) for k, n in re.findall(r"^\s*(\.\w+)\s+(\d+)", raw, re.M)}
    binary = root / "program.bin"
    sp.run([tools / "avr-objcopy.exe", "-O", "binary", "-j", ".text", "-j", ".data", elf, binary], check=True)
    data = binary.read_bytes()
    assert len(data) >= sections[".text"] + sections[".data"]
    ram = sections[".data"] + sections[".bss"] + sections.get(".noinit", 0)
    measurements = dict(flash=len(data), ram=ram, sha256=hashlib.sha256(data).hexdigest())
    print("R34_BUILD", row["key"], mode, len(data), ram, flush=True)
    if detail and mode in ("before", "both"):
        dest = output / row["key"]
        d = dest / mode
        d.mkdir(parents=True)
        (d / "size.json").write_text(
            json.dumps(dict(board=row["board"], commit=BASE if mode == "before" else pinned))
        )
        (dest / (mode + "-loader-check.bin")).write_bytes(data)
        shutil.copyfile(elf, d / "firmware.elf")
        # Validate the temporary IDE output in place. No HEX in the CI artifacts.
        ihex = runpy.run_path(str(HERE.parent / "pc136-size-20/offline/verify.py"))["ihex"]
        assert ihex(build / "Cart_Reader.ino.hex") == data
        shutil.copyfile(build / "Cart_Reader.ino.hex", root / (mode + ".hex"))
        for exe, flags, path in [
            ("avr-nm", ["-S", "--size-sort", "-C"], d / "avr-nm.txt"),
            ("avr-nm", ["-S", "--size-sort", "--radix=d", "--demangle"], dest / (mode + "-symbols.txt")),
            ("avr-objdump", ["-d", "-z", "-C"], d / "avr-objdump.txt"),
        ]:
            path.write_bytes(sp.check_output([tools / (exe + ".exe"), *flags, elf]))
    return measurements


def linked(row, after):
    dest = output / row["key"]
    profile = "fast14" if row["key"].startswith("usual") else "standard6"
    sp.run(
        [sys.executable, ".github/scripts/pc136-linked.py", dest / "before", dest / "both", profile, "--nes"],
        check=True,
    )
    guard = json.loads((dest / "both/protected-comparison.json").read_text())
    count = runpy.run_path(str(HERE.parent / "pc136-size-17/check-prg.py"))["count"]
    old, new = [count(dest / n) for n in ("before", "both")]
    print("R34_PRG", row["key"], old["total"], new["total"], flush=True)
    assert all(new["total"][k] <= old["total"][k] for k in ("size", "ldd", "std"))
    assert guard["compared_pc_function_count"] >= 24 and guard["compared_support_function_count"] == 11
    if row["key"] == "usual-HW3-1":
        libs = book / "libraries"
        (clock,) = (libs / "Etherkit_Si5351").rglob("si5351.cpp")
        sp.run([sys.executable, "tests/pc136-size-14/check-clock.py", clock.parent], check=True)
        sp.run(
            [sys.executable, "tests/pc136-size-15/check-oled.py", libs / "U8g2/src/clib", dest, "before"],
            check=True,
        )
    # Reuse the previous ELF and bus checks in a temporary directory.
    # The IDE creates HEX as part of compilation. Keep it off the artifact path.
    if "programmer" in row["key"]:
        checks = runpy.run_path(str(HERE / "offline/verify.py"))
        print("R34", row["key"], checks["check_calls"](dest))
    elif guard["status"] == "ok":
        check = runpy.run_path(str(HERE.parent / "pc136-size-26/offline/verify.py"))["check"]
        review = root / "verify" / row["key"]
        shutil.copytree(dest, review)
        for mode in ("before", "both"):
            shutil.copyfile(root / (mode + ".hex"), review / (mode + ".hex"))
        check(review, dict(key=row["key"], before=ref[row["key"]], both=after))
        check_calls = runpy.run_path(str(HERE / "offline/verify.py"))["check_calls"]
        print("R34", row["key"], check_calls(review))
        shutil.rmtree(review)
    return guard


# Keep each original shard stable. The last two rebuild the full programmer variants.
rows = list(enumerate(profiles()))
assert total == 18 and len(rows) == 103
if shard >= 16:
    batch = [rows[101 + shard - 16]]
elif shard < 8:
    batch = [rows[shard]] + rows[8 + shard : 32 : 8]
else:
    batch = rows[32 + shard - 8 : 101 : 8]
for i, row in batch:
    key = row["key"]
    before = ref[key]
    result = dict(key=key, before=before)
    detail = i < 8 or i >= 101
    if detail:
        assert compile_one(row, "before", True) == before, "R33 baseline mismatch"
        if i >= 101:
            for mode in GROUPS:
                result[mode] = compile_one(row, mode, False)
    after = compile_one(row, "both", detail)
    # These boards exclude FLASH8 and FLASH16. Verify this in the exact
    # staged Config.h so the combined image can serve as the common build.
    if i < 8:
        config = (src / "Config.h").read_text()
        assert not re.search(r"^#define ENABLE_FLASH(?:8|16)\b", config, re.M)
        result["common"] = after
    result["both"] = after
    if detail:
        result["guard"] = linked(row, after)
        if i >= 101:
            verify = runpy.run_path(str(HERE / "offline/verify.py"))
            result["sdBuffer"] = verify["programmer_guard"](output / key, result["guard"])
            print("R34_BUFFER", key, result["sdBuffer"], flush=True)
    result["pass"] = (
        after["flash"] < before["flash"]
        and after["ram"] <= before["ram"]
        and (after["flash"] + 255) // 256 * 256 <= (245760 if row["board"] == "HW3" else 253952)
        and (not detail or ("sdBuffer" in result if i >= 101 else result["guard"]["status"] == "ok"))
    )
    print(
        "R34_RESULT",
        key,
        after["flash"] - before["flash"],
        after["ram"] - before["ram"],
        result["pass"],
        flush=True,
    )
    results.append(result)
    (output / f"shard-{shard}.json").write_text(json.dumps(results, indent=2))
if not all(r["pass"] for r in results):
    raise SystemExit("Review linked comparison or size growth")
