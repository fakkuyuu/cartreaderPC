"""Verify the HW3 preset subset against the Etherkit header used by R39."""
from pathlib import Path
import re
import sys

src = Path(__file__).resolve().parents[2] / "Cart_Reader"
local = (src / "ReaderClockRegisters.h").read_text()
original = (Path(sys.argv[1]) / "si5351.h").read_text(encoding="utf-8-sig")


def macros(text):
    return dict(re.findall(r"^#define[ \t]+(\w+)[ \t]+(.+)$", text, re.M))


expected = macros(original)
subset = macros(local)
assert len(subset) == 23
for name, value in subset.items():
    assert value == expected[name], name

for name in ("si5351_clock", "si5351_pll"):
    def members(text):
        enumerators = re.search(r"enum " + name + r"\s*\{([^}]+)\}", text)[1]
        return [s.strip() for s in enumerators.split(",")]
    used = members(local)
    assert used and used == members(original)[:len(used)]

print("PASS fixed clock registers and PLL / clock numbering")
