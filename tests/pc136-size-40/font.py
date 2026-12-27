"""Repack the 95 printable glyphs from the actual integrated U8g2 font."""
from pathlib import Path
import re

HEADER = """// SPDX-License-Identifier: CC-BY-SA-3.0
// HaxrCorp 4089, copyright sahwar 2009
// https://fontstruct.com/fontstructions/show/192981/haxrcorp_4089
// https://creativecommons.org/licenses/by-sa/3.0/
// Repacked from U8g2 2.35.30 u8g2_font_haxrcorp4089_tr by tests/pc136-size-40/font.py.
// Same pixels and advances. Six little-endian offsets, then 16 glyphs per
// group. Per glyph: top/length, height/width, row-major bits (LSB first).
#pragma once
#include <avr/pgmspace.h>
static const uint8_t readerFont[] PROGMEM = {
"""


def pack(font):
    assert len(font) == 935 and font[0] == 95
    index, records = bytearray(), bytearray()
    start = 23
    for code in range(32, 127):
        assert font[start] == code
        end = start + font[start+1]
        bits = int.from_bytes(font[start+2:end], "little")

        def take(n):
            nonlocal bits
            result = bits & ((1 << n) - 1)
            bits >>= n
            return result

        def offset(n):
            return take(n) - (1 << (n - 1))

        w, h = take(font[4]), take(font[5])
        x, y, advance = (offset(n) for n in font[6:9])
        assert x == 0 and 0 <= h + y < 16 and h < 16
        assert (w, h, advance) == (0, 0, 2) or (w + 1 == advance and 0 < w < 16)
        pixels = []
        while len(pixels) < w * h:
            run = [0] * take(font[2]) + [1] * take(font[3])
            assert run
            while True:
                pixels.extend(run)
                if len(pixels) >= w * h or not take(1):
                    break
        assert len(pixels) == w * h
        size = (len(pixels) + 7) // 8
        assert size + 2 < 16
        if not code % 16:
            index.extend((12 + len(records)).to_bytes(2, "little"))
        records.extend([(h + y) * 16 + size + 2, h * 16 + advance - 1])
        records.extend(sum(bit << i for i, bit in enumerate(pixels)).to_bytes(size, "little"))
        start = end
    return bytes(index + records)


def read_font(folder, symbol):
    nm = (folder / "avr-nm.txt").read_text(encoding="utf-8-sig")
    match = re.search(r"^(\w+) (\w+) [tT] " + symbol + r"$", nm, re.M)
    assert match, symbol
    addr, size = (int(s, 16) for s in match.groups())
    assert 0 < addr < addr + size <= 65536
    return (folder / "linked.bin").read_bytes()[addr:addr+size]


def header(data):
    lines = ["  " + ", ".join("0x%02x" % b for b in data[i:i+12]) + "," for i in range(0, len(data), 12)]
    return HEADER + "\n".join(lines) + "\n};\n"


if __name__ == "__main__":
    import sys
    print(header(pack(read_font(Path(sys.argv[1]), "u8g2_font_haxrcorp4089_tr"))), end="")
