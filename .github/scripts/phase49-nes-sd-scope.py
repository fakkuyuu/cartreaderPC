#!/usr/bin/env python3
"""A diagnostic NES SD experiment: preserve the generic strict gate, and
verify the exact changed source scope independently. Not a size adoption."""
import json
import re
import subprocess
from pathlib import Path
BASE = "a7ba0d65b177ee2a8d3d8d57b06356a49ea8bb15"
HEAD = "bacb99c3fdc9af500cdc02acb5756aeec2087e3d"
request = json.load(open("tests/phase49/request.json"))
assert request["id"] == "phase54-fast14-nes-sd-fastcrc"
assert request["base"] == BASE and not request["auto_integrate"]
assert request["candidates"][0]["head"] == HEAD
result = json.load(open("nes-candidate/results.json", encoding="utf-8-sig"))
assert result["request"] == {"id":"nes-sd-fastcrc", "base":BASE, "head":HEAD}
assert result["status"] == "ok" and result["baseline_matches_local"]
assert result["source_guard"]["status"] == "changed_protected_source"
assert result["source_guard"]["violations"] == ["Cart_Reader/NES.ino"]
for key in ("speed_guard", "hw5_guard"):
    assert result[key]["status"] == "ok", (key, result[key])
def git(*args):
    return subprocess.check_output(["git", *args], text=True)
def source(commit, name):
    return git("show", commit+":Cart_Reader/"+name).replace("\r\n","\n")
assert set(git("diff","--name-only",BASE,HEAD).splitlines()) == {
    "Cart_Reader/NES.ino", "Cart_Reader/Cart_Reader.ino", "Cart_Reader/NesSdDumpP54.h"}
old, new = source(BASE,"NES.ino"), source(HEAD,"NES.ino")
start = old.index("void read_NES(")
end = old.index("\nvoid readRom_NES()", start)
new_start = new.index("// Only full physical NES ROM dumps activate the observer.")
new_end = new.index("\nvoid readRom_NES()", new_start)
expected = old[:start] + new[new_start:new_end] + old[end:]
for name in ("dumpPRG_pulsem2", "dumpCHR_pulsem2", "dumpPRG", "dumpCHR", "dumpCHR_M2"):
    pattern = r"(void "+name+r"\([^\n]*\)\s*\{[\s\S]*?)(  writeSdBufferBlock\(\);)(\n\})"
    expected, count = re.subn(pattern, r"\g<1>  writeNesRomBlockP54();\g<3>", expected)
    assert count == 1, name
anchor = "              if (chrcheck != 0xFF)\n                writeSdBufferBlock();"
assert expected.count(anchor) == 1
expected = expected.replace(anchor, anchor.replace("writeSdBufferBlock()", "writeNesRomBlockP54()"))
assert expected == new, "Unexpected NES mapper / read path edits"
Path("nes-validation").mkdir(exist_ok=True)
Path("nes-validation/manifest.json").write_text(json.dumps({"base":BASE,"commit":HEAD}))
print("Exact NES source scope: read_NES and six ROM block-write hooks only; existing protected PC/SD linked checks passed. Hardware mapper and timing checks still required.")
