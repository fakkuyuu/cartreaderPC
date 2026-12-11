#!/usr/bin/env python3
"""Keep the generic size gate strict; validate the diagnostic source scope."""
import json
import subprocess
from pathlib import Path
BASE = "a87e7e2b2ffa68a3587b173a3cdd52ac44804022"
HEAD = "538a08e15e2f4c7de670cbfd8a015d769c63498c"
request=json.load(open("tests/phase49/request.json"))
assert request["id"]=="phase56-fast14-indexed-text-unified"
assert request["base"]==BASE and request["auto_integrate"] is False
assert request["candidates"][0]["head"]==HEAD
result=json.load(open("indexed-candidate/results.json",encoding="utf-8-sig"))
assert result["request"]=={"id":"indexed-text-unified","base":BASE,"head":HEAD}
assert result["status"]=="ok" and result["baseline_matches_local"]
assert result["source_guard"]["status"]=="changed_protected_source"
def git(*args):
    return subprocess.check_output(["git",*args],text=True)
expected={
    "Cart_Reader/Cart_Reader.ino","Cart_Reader/IndexedTextDbP55.h",
    "Cart_Reader/NES.ino","Cart_Reader/GBA.ino","Cart_Reader/SNES.ino",
    "Cart_Reader/PCE.ino","Cart_Reader/FLASH_CPS3.ino","Cart_Reader/LOOPY.ino",
    "pc/indexed_text_db.py","pc/test_indexed_text_db.py",
    "pc/test_indexed_text_db.cpp","sd/INDEXED_TEXT_DB.md"
}
assert set(git("diff","--name-only",BASE,HEAD).splitlines())==expected
def read(commit,path):
    return git("show",commit+":"+path).replace("\r\n","\n")
def restrict(path,start,end):
    old,new=read(BASE,path),read(HEAD,path)
    a,b=old.index(start),old.index(end,old.index(start))
    c,d=new.index(start),new.index(end,new.index(start))
    assert old[:a]==new[:c] and old[b:]==new[d:],path
restrict("Cart_Reader/NES.ino","void getMapping() {","static void readDatabaseEntry(FsFile& database, struct database_entry* entry) {")
restrict("Cart_Reader/GBA.ino","static void findGbaSaveInfoR83_GBA(char* cartID, char* saveTypeStr) {","void getCartInfo_GBA() {")
restrict("Cart_Reader/SNES.ino","void checkAltConf(char crcStr[9]) {","// Read header")
path="Cart_Reader/PCE.ino"
old,new=read(BASE,path),read(HEAD,path)
anchor="      formatFixedHex(crc_file, crc, 8);\n\n      //Search for same CRC in list"
assert old.count(anchor)==1
assert new==old.replace(anchor,anchor.replace("\n\n","\n      seekDbRecordFast(script, 0, crc_file);\n\n"))
for path, before, after in (
    ("Cart_Reader/FLASH_CPS3.ino", '  if (myFile.open("cps3.txt", O_READ)) {\n    while (myFile.available()) {',
     '  if (myFile.open("cps3.txt", O_READ)) {\n    seekDbRecordFast(myFile, 0, crcStr);\n    while (myFile.available()) {'),
    ("Cart_Reader/LOOPY.ino", "  bool found;\n\n  resetStorageDirectory();\n  if (!myFile.open(database, O_READ)) {\n    return false;\n  }\n  while (myFile.available()) {",
     "  bool found = false;\n\n  resetStorageDirectory();\n  if (!myFile.open(database, O_READ)) {\n    return false;\n  }\n  seekDbRecordFast(myFile, 0, crcStr);\n  while (myFile.available()) {"),
):
    original = read(BASE,path)
    assert original.count(before)==1 and read(HEAD,path)==original.replace(before,after), path
PREVIOUS = "d04b5f9afc695a1e3432c218b14dc29ec9975392"
changed = set(git("diff","--name-only",PREVIOUS,HEAD).splitlines())
assert changed == {
    "Cart_Reader/Cart_Reader.ino","Cart_Reader/GBA.ino","Cart_Reader/NES.ino",
    "Cart_Reader/SNES.ino","Cart_Reader/IndexedTextDbP55.h","sd/INDEXED_TEXT_DB.md",
    "Cart_Reader/FLASH_CPS3.ino","Cart_Reader/LOOPY.ino","pc/indexed_text_db.py"
}, changed
for p in ("Cart_Reader/Cart_Reader.ino","Cart_Reader/NES.ino","Cart_Reader/GBA.ino","Cart_Reader/SNES.ino"):
    assert "seekInitialDbP52(" not in read(HEAD,p)
common=read(HEAD,"Cart_Reader/Cart_Reader.ino")
s=common[common.index("static void seekDbRecordFast("):common.index("// Connected SD verification only:")]
assert "file.read(" not in s and "seekIndexedTextP55" in s
assert 'strcmp_P(database, PSTR("5200.txt"))' not in common
assert "Non-FAST14 cores still use" not in common
assert set(row["feature_profile"] for row in result["feature_measurements"]) == set(["extra-CPS3-FLASH16-FLASH8-GBX","extra-GBX-LOOPY","extra-5200-COLV-GBX-INTV-JAGUAR-LYNX-PCW-POKE-WSV"])
assert all(row["head"]["status"] == "ok" for row in result["feature_measurements"])
# Same PC tests as the first indexed build; separately compare linked
# kernels against the original, known pre-index baseline via size guard.
Path("indexed-validation").mkdir(exist_ok=True)
Path("indexed-validation/manifest.json").write_text(json.dumps({"base":PREVIOUS,"commit":HEAD}))
print("Scoped DB changes passed; old physical SD scanning implementation removed. Hardware latency not measured.")
