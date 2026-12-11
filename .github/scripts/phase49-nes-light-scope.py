#!/usr/bin/env python3
"""Verify the reviewed lightweight NES experiment without relaxing the generic guard."""
import json
import subprocess
from pathlib import Path
BASE = "a7ba0d65b177ee2a8d3d8d57b06356a49ea8bb15"
HEAD = "a87e7e2b2ffa68a3587b173a3cdd52ac44804022"
request = json.load(open("tests/phase49/request.json"))
assert request["id"] == "phase54-fast14-nes-sd-light"
assert request["base"] == BASE and not request["auto_integrate"]
assert request["candidates"][0]["head"] == HEAD
result = json.load(open("nes-candidate/results.json", encoding="utf-8-sig"))
assert result["request"] == {"id":"nes-sd-light", "base":BASE, "head":HEAD}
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
    "Cart_Reader/NES.ino", "Cart_Reader/Cart_Reader.ino"}
old,new=source(BASE,"NES.ino"),source(HEAD,"NES.ino")
a=old.index("void read_NES(")
b=old.index("\nvoid readRom_NES()",a)
c=new.index("void read_NES(")
d=new.index("\nvoid readRom_NES()",c)
assert old[:a]==new[:c] and old[b:]==new[d:]
body=new[c:d]
for call in ('readPRG(true);','readCHR(true);','closeCurrentFile();','compareCRC("nes.txt", 0, renamerom, headersize);'):
    assert body.count(call)==1, call
assert body.index("readPRG(true);") < body.index("readCHR(true);") < body.index("closeCurrentFile();") < body.index('compareCRC("nes.txt", 0')
assert "FASTCRC" not in body and "compareCRCWithSource" not in body
old,new=source(BASE,"Cart_Reader.ino"),source(HEAD,"Cart_Reader.ino")
pairs=[
('          for (byte z = 0; z < 16; z++) {\n            myFile.write(iNES_HEADER[z]);\n          }\n          closeCurrentFile();',
 '          if (myFile.write(iNES_HEADER, sizeof(iNES_HEADER)) != sizeof(iNES_HEADER))\n            fatalSdError();\n          closeCurrentFile();'),
('        print_Msg(F(" -> "));\n        updateSdVerifyDisplay();',
 '        print_Msg(F(" -> "));\n#ifdef ENABLE_NES\n        // The NES menu renders the title and final prompt together.\n        if (mode == CORE_NES) updateDisplay(false, false);\n        else\n#endif\n          updateSdVerifyDisplay();'),
('          if (!sdVerifyFastDisplay()) delay(100);',
 '          if (!sdVerifyFastDisplay()\n#ifdef ENABLE_NES\n              && mode != CORE_NES\n#endif\n              ) delay(100);')]
for a,b in pairs:
    assert old.count(a)==1
    old=old.replace(a,b)
assert old==new
Path("nes-light-validation").mkdir(exist_ok=True)
Path("nes-light-validation/manifest.json").write_text(json.dumps({"base":BASE,"commit":HEAD}))
print("NES mapper/read functions unchanged in source. CRC readback retained; exact completion tail reviewed. Existing protected SD/PC instruction checks passed. Physical speed remains untested.")
