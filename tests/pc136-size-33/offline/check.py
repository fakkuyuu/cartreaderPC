"""Compare actual R32/R33 programmer functions against the same host mocks."""

from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from changes import BASE, ROOT, source


def body(text, name):
    match = re.search(
        r"^(?:static )?(?:void|bool|byte) " + name + r"\([^;{}\n]*\) \{.*?^\}", text, re.M | re.S
    )
    assert match, name
    return match[0] + "\n"


with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    for mode, ref in [("before", BASE), ("after", "HEAD")]:
        text = source(ref, "FLASH.ino").decode().replace("\r\n", "\n")
        functions = (
            ["applyCFIQueryMode"]
            if mode == "before"
            else ["reproCfiKindR10", "applyReproCfiModeR10", "formatFlashLowerHex", "identifyCommonFlash"]
        )
        functions += [
            "id_Flash8",
            "id_Flash16",
            "identifyCFI_Flash",
            "adjustFileSizeOffset",
            "printFlash",
            "printFlash16",
            "print_Eprom",
        ]
        code = "void printFlash(int);\n" + "".join(body(text, f) for f in functions)
        (d / (mode + ".h")).write_text(code)
    sketch = source("HEAD", "Cart_Reader.ino").decode().replace("\r\n", "\n")
    (d / "hex.h").write_text(body(sketch.replace("__attribute__((noinline)) ", ""), "formatFixedHex"))
    sp.run(
        [
            "g++",
            "-std=gnu++11",
            "-Wall",
            "-Werror",
            "-Os",
            "-I",
            d,
            "-I",
            ROOT / "Cart_Reader",
            HERE / "events.cpp",
            "-o",
            d / "test",
        ],
        check=True,
    )
    sp.run([d / "test"], check=True)
