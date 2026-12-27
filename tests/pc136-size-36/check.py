"""Exercise the production compressor and compare the two programmer ID paths with R35."""
import json
from pathlib import Path
import re
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Cart_Reader"
BASE = "8b96a77b3ca8caf33b5ea14f38b6c45280eb4ae8"


def run(d, source, *flags):
    sp.run(["g++", "-std=gnu++11", "-Os", "-Wall", "-Werror", "-I", d, "-I", SRC,
            "-I", ROOT / ".github/scripts/pc136-host", *flags, source, "-o", d / "test"], check=True)
    sp.run([d / "test"], check=True, timeout=45)


def messages(d):
    text = "\n".join(p.read_text(encoding="utf-8") for p in SRC.glob("*.ino"))
    literals = re.findall(r'UI_TEXT\((".*?")\)', text)
    shared = re.findall(r'UI_SHARED\((\w+)\)', text)
    assert text.count("UI_TEXT(") == len(literals) > 300
    assert text.count("UI_SHARED(") == len(shared) > 100
    cases = set(literals)
    alphabet = "".join(map(chr, range(32, 127)))
    for n in range(8):
        for tail in ["", alphabet, " detected", "...", ": ", "erified OK", " detected...", "FLASHROM"]:
            cases.add(json.dumps(" " * n + tail))
    tests = [f"check(UI_TEXT({s}), {s});" for s in sorted(cases)]
    tests += [f"check(UI_SHARED({s}), SharedFlashText::{s});" for s in sorted(set(shared))]
    labels = re.findall(r'(UI_(?:SHARED_)?LABEL)\((chip\w+), (.+?)\);', text)
    assert len(labels) == 24
    for macro, name, value in labels:
        expected = ("SharedFlashText::" if "SHARED" in macro else "") + value
        tests.append(f"{macro}({name}, {value}); check(UI_LABEL_PTR(&{name}), {expected});")
    (d / "messages.inc").write_text("\n".join(tests))
    fixture = (HERE.parent / "pc136-size-31/offline/events.cpp").read_text()
    fixture = fixture.replace("#define FS(x) (x)", "#define FS(x) reinterpret_cast<const char*>(x)")
    fixture = fixture.replace("  checkOutputs();", """  checkOutputs();
  // A failed write inside a phrase must stop this destination immediately.
  display.left = 2;
  emitMessage(display, UI_TEXT("FLASHROM"));
  expect("dFdL!");
  display.left = -1;
  for (int i = 0; i < 31; ++i) {
    const char* start = PackedUi::dictionary + PackedUi::offsets[i];
    assert(strlen(start) + PackedUi::offsets[i] + 1 == PackedUi::offsets[i+1]);
  }""")
    (d / "messages.cpp").write_text(fixture)
    for flags in ([], ["-DSMALL"], ["-DPC136_DISABLE_AUTO_OPTIMIZE"]):
        run(d, d / "messages.cpp", *flags)
        print("PASS", len(tests), "messages and label pointers", flags or ["packed"])


def body(s, name):
    return re.search(r"^(?:static )?(?:void|bool|word|byte) " + name +
                     r"\([^;{}\n]*\) \{.*?^\}", s, re.M | re.S)[0] + "\n"


def programmers(d):
    old = sp.check_output(["git", "show", BASE + ":Cart_Reader/FLASH.ino"], cwd=ROOT).decode().replace("\r\n", "\n")
    new = (SRC / "FLASH.ino").read_text(encoding="utf-8")
    assert old[:old.index("// IDs shared")] == new[:new.index("// R36.")]
    assert old[old.index("  } else if (secondID == 1)"):] == new[new.index("  } else if (secondID == 1)"):]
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


with tempfile.TemporaryDirectory() as tmp:
    programmers(Path(tmp))
    messages(Path(tmp))
