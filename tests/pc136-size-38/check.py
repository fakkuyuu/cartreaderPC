"""Run production Flash functions against the integrated version on the host."""
from pathlib import Path
import re
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Cart_Reader"
BASE = "0a2b270b88feae32e2967c906e260a5e2bf67ab3"


def versions(tab):
    path = "Cart_Reader/" + tab + ".ino"
    old = sp.check_output(["git", "show", BASE + ":" + path], cwd=ROOT)
    return old.decode().replace("\r\n", "\n"), (ROOT / path).read_text(encoding="utf-8")


def body(text, name):
    return re.search(r"^(?:static )?(?:inline __attribute__\(\(always_inline\)\) )?\w+ " + name +
                     r"\([^;{}\n]*\) \{.*?^\}", text, re.M | re.S)[0] + "\n"


def check_tabs():
    for tab in ("GB", "SNES", "SFM"):
        old, new = versions(tab)
        assert re.sub(r"READ_STATE16\((romType|romSize|numBanks|flashid)\)", r"\1", new) == old, tab
    # Inline the new helpers in text to check all eleven command sequences.
    for tab, name, count in [("GBA", "unlockRepro_GBA", 5), ("GBM", "sendFlashCommand_GBM", 6)]:
        old, new = versions(tab)
        helper = body(new, name)
        begin = new.index("static void " + name)
        new = new[:begin] + new[new.index(helper) + len(helper) + 1:]

        def expand(call):
            commands = helper.splitlines()[1:-1]
            return "\n".join(call[1] + line.strip().replace("command", call[2]) for line in commands)

        result, n = re.subn(r"^( +)" + name + r"\((\w*)\);", expand, new, flags=re.M)
        assert n == count and result == old, tab


def run(d, source):
    sp.run(["g++", "-std=gnu++11", "-Os", "-Wall", "-Werror", "-I", d, "-I", SRC,
            "-I", ROOT / ".github/scripts/pc136-host", source, "-o", d / "test"], check=True)
    sp.run([d / "test"], check=True, timeout=45)


def programmers(d):
    old, new = versions("FLASH")
    # The data/strobe phases including all explicit wait cycles remain verbatim.
    for name, start in [("writeByte_Flash", "// Data\n  PORTC"), ("readByte_Flash", "// Arduino running")]:
        assert body(old, name).split(start)[1] == body(new, name).split(start)[1]
    assert old[old.index("static void updateFlashProgress"):] == new[new.index("static void updateFlashProgress"):]
    for mode, text in (("old", old), ("new", new)):
        bus = ["writeByte_Flash", "readByte_Flash"]
        writer = ["writeByteCommandShift_Flash", "busyCheck29LV640", "writeFlash29LV640",
                  "writeFlash29F800", "writeFlash29GL", "eraseFlash28FXXX", "writeFlash28FXXX"]
        if mode == "old":
            writer[5:5] = ["writeFlashLH28F0XX", "writeFlashE28FXXXJ3A"]
        else:
            bus[:0] = ["setMappedAddress_Flash", "setByteAddress_Flash"]
            writer[2:2] = ["programFlash29", "waitFlash28Ready", "programFlash28"]
        for group, names in (("bus", bus), ("writer", writer)):
            (d / f"{mode}-{group}.h").write_text("".join(body(text, name) for name in names))
    run(d, HERE / "flash.cpp")

    # Use the R33/R36 exhaustive ID, CFI and geometry fixture with this pair.
    names = """reproCfiKindR10 applyReproCfiModeR10 formatFlashLowerHex setChipSize128K readProgrammerWord
               printProgrammerWords identifyCommonFlash id_Flash8 id_Flash16 identifyCFI_Flash
               adjustFileSizeOffset printFlash printFlash16 print_Eprom""".split()
    for mode, source in [("before", old), ("after", new)]:
        code = "void printFlash(int);\n#define lowByte(v) byte(v)\n"
        (d / (mode + ".h")).write_text(code + "".join(body(source, n) for n in names))
    core = (SRC / "Cart_Reader.ino").read_text(encoding="utf-8")
    (d / "hex.h").write_text(body(core.replace("__attribute__((noinline)) ", ""), "formatFixedHex"))
    fixture = (HERE.parent / "pc136-size-33/offline/events.cpp").read_text()
    fixture = fixture[:fixture.index("#define UI_SHARED")] + """#define PROGMEM
#define F(x) x
#define FS(x) reinterpret_cast<const char*>(x)
#define pgm_read_word(p) (*(p))
#define pgm_read_ptr(p) (*(p))
#include "SharedFlashText.h"
#include "PackedMessages.h"
static const char ATTENTION_3_3V[] = "ATTENTION 3.3V";
""" + fixture[fixture.index("#define press_button_STR"):]
    (d / "ids.cpp").write_text(fixture)
    run(d, d / "ids.cpp")


check_tabs()
with tempfile.TemporaryDirectory() as tmp:
    programmers(Path(tmp))
