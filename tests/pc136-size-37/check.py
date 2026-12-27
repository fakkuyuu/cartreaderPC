"""Compare the R37 menu tables with the R36 sources, including partial lists."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Cart_Reader"
BASE = "327c33bfb90699b4ec9e2d63fa77ee289ece6f36"


@lru_cache(None)
def before(name):
    return sp.check_output(["git", "show", BASE + ":Cart_Reader/" + name],
                           cwd=ROOT).decode().replace("\r\n", "\n")


def after(name):
    return (SRC / name).read_text(encoding="utf-8")


def normalize(s):
    return s.replace("static constexpr char ", "static const char ")


def fixtures():
    # Shared strings include three aliases into other labels. Require the
    # initializer text and offsets to survive the constexpr conversion.
    assert normalize(before("SharedFlashText.h")) == normalize(after("SharedFlashText.h"))
    old_constants = before("OSCR.cpp")
    new_constants = after("OSCR.h")
    tables = []
    for tab in sorted(SRC.glob("*.ino")):
        if "MENU_TABLE(" not in after(tab.name):
            continue
        old = before(tab.name)
        new = after(tab.name)
        for name, args in re.findall(r"^MENU_TABLE\((\w+), (.+?)\);", new, re.M):
            match = re.search(r"^static const char *\* *const " + name +
                              r"\[\] PROGMEM = \{ *(" + re.escape(args) + r") *\};", old, re.M)
            assert match, (tab, name, args)
            lines = ["{"]
            for label in args.split(", "):
                if label.startswith("SharedFlashText::"):
                    continue
                if label.startswith("FSTRING_"):
                    value = re.search(r"^constexpr char PROGMEM " + label + r'\[\] = ".+?";', old_constants, re.M)[0]
                    assert "static " + value in new_constants
                    lines.append("static " + value)
                else:
                    owner = "FLASH.ino" if label == "flashMenuItemWrite" else tab.name
                    value = re.search(r"^static constexpr char " + label + r'\[\] PROGMEM = ".+?";', after(owner), re.M)[0]
                    assert normalize(value) in normalize(before(owner))
                    lines.append(value)
            lines += [f"MENU_TABLE({name}, {args});", f"const char* const original[] = {{{args}}};",
                      f"compare({name}, original);", "}"]
            tables.append("\n".join(lines))
    assert len(tables) == 56, len(tables)
    return "\n".join(tables)


def counters():
    # Normalize just the permitted size reductions and prove no other
    # changes to I/O loops, branches or error paths in these three tabs.
    for name, start in [("FLASH.ino", "void blankcheck_Flash()"),
                        ("MD.ino", "void writeSram_MD()"), ("GB.ino", "// Write AMD type flashrom")]:
        text = after(name).split(start, 1)[1]
        for old, new in [("blank = 0;", "clearFlashCount();"), ("blank = 1;", "beginBlankCheck();"),
                         ("romBanks", "romBankCount_GB()"), ("blank++;", "countFlashMismatch();")]:
            text = text.replace(new, old)
        for field in ("flashSize", "blank", "sramBase"):
            text = text.replace("READ_STATE32(" + field + ")", field)
        previous = before(name).split(start, 1)[1].replace("++blank;", "blank++;")
        # Existing READ_STATE32 calls are unchanged.
        for field in ("flashSize", "blank", "sramBase"):
            previous = previous.replace("READ_STATE32(" + field + ")", field)
        assert text == previous, name


with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    (d / "lists.inc").write_text(fixtures())
    counters()
    for flags in (["-DHW3"], ["-DHW5"], ["-DHW3", "-DSMALL"], ["-DHW3", "-DPC136_DISABLE_AUTO_OPTIMIZE"]):
        sp.run(["g++", "-std=gnu++11", "-Wall", "-Werror", "-Os", "-I", d, "-I", SRC,
                "-I", ROOT / ".github/scripts/pc136-host", *flags, HERE / "menus.cpp", "-o", d / "menus"],
               check=True)
        sp.run([d / "menus"], check=True)
