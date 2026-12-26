"""Run the original and new menu, bus and filter logic with identical inputs."""
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from changes import BASE, HEAD, ROOT, source


def body(text, name):
    match = re.search(r"^(?:static )?(?:void|bool|word|byte|unsigned long) " + name +
                      r"\([^;{}\n]*\) \{.*?^\}", text, re.M | re.S)
    assert match, name
    return match[0] + "\n"


with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    for mode, ref in [("before", BASE), ("after", HEAD)]:
        s = source(ref, "FLASH.ino").decode().replace("\r\n", "\n")
        core = source(ref, "Cart_Reader.ino").decode().replace("\r\n", "\n")
        code = body(core.replace("__attribute__((noinline)) ", ""), "formatFixedHex")
        code += "void formatByteHex(char* p,byte n){formatFixedHex(p,n,2);}\n"
        code += "void formatWordHex(char* p,word n){formatFixedHex(p,n,4);}\n"
        code += body(s, "formatFlashLowerHex")
        code += "void println_Msg(const __FlashStringHelper*);\n"
        if mode == "after":
            for name in ("usesLv640Writer startProgrammerTimer stopProgrammerTimer selectProgrammerFile "
                         "showProgrammerTime readProgrammerId updateFlashProgress readFlashBlock nextReproBlock "
                         "readProgrammerWord verifyProgrammerWords readProgrammerWords printProgrammerWords").split():
                code += body(s, name)
        code += body(core, r"println_Msg(?=\(const __FlashStringHelper\*)")
        for name in ("idFlash39SF040 idFlash29F032 idFlash29F1610 idFlash28FXXX blankcheck_Flash "
                     "readFlash blankcheckWordP52 blankcheck16 blankcheck_Eprom verifyFlash16 verify_Eprom "
                     "readFlash16 read_Eprom printFlash16 print_Eprom flashromMenu8 flashromMenu16 epromMenu").split():
            code += body(s, name)
        # Run the actual single-chip wrap decisions without millions of mocked bus reads per case.
        for op, var in [("verifyFlash", "currByte"), ("writeCFI_Flash", "currAddr")]:
            text = body(s, op + r"(?=\(byte)")
            start = text.index(" += 512) {") + len(" += 512) {")
            wrap = text[start:text.index("readSdBufferBlock();", start)]
            code += ("unsigned long wrap_" + op + "(unsigned long " + var +
                     ",byte currChip,byte totalChips,bool reversed) {" + wrap + "\nreturn " + var + ";}\n")
        (d / (mode + ".h")).write_text(code)
    sp.run(["g++", "-std=gnu++11", "-Wall", "-Werror", "-Os", "-I", d, "-I", ROOT / "Cart_Reader",
            HERE / "events.cpp", "-o", d / "test"], check=True)
    sp.run([d / "test"], check=True)


    # Replay the complete R33 ID fixture against both current sources. The
    # low and high byte macros are the same unsigned casts as on the Mega.
    for mode, ref in [("before", BASE), ("after", HEAD)]:
        s = source(ref, "FLASH.ino").decode().replace("\r\n", "\n")
        names = ["reproCfiKindR10", "applyReproCfiModeR10", "formatFlashLowerHex"]
        if mode == "after":
            names += ["setChipSize128K", "readProgrammerWord", "printProgrammerWords"]
        names += ["identifyCommonFlash", "id_Flash8", "id_Flash16", "identifyCFI_Flash",
                  "adjustFileSizeOffset", "printFlash", "printFlash16", "print_Eprom"]
        code = "void printFlash(int);\n#define lowByte(v) byte(v)\n"
        (d / (mode + ".h")).write_text(code + "".join(body(s, name) for name in names))
    (d / "hex.h").write_text(body(core.replace("__attribute__((noinline)) ", ""), "formatFixedHex"))
    fixture = HERE.parents[1] / "pc136-size-33/offline/events.cpp"
    sp.run(["g++", "-std=gnu++11", "-Wall", "-Werror", "-Os", "-I", d, "-I", ROOT / "Cart_Reader",
            fixture, "-o", d / "ids"], check=True)
    sp.run([d / "ids"], check=True)
