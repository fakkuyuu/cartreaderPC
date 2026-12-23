"""Compare linked AVR code for the R16 and R17 NES PRG paths."""
import json
from pathlib import Path
import re
import sys


def count(directory):
    names = ("readPRG(bool)", "dispatchPrg_NES(unsigned char, int)")
    spans = {}
    for line in (directory / "avr-nm.txt").read_text().splitlines():
        fields = line.split(maxsplit=3)
        if len(fields) == 4 and fields[2] in "tT" and fields[3] in names:
            start, size = (int(v, 16) for v in fields[:2])
            assert fields[3] not in spans and size > 0
            spans[fields[3]] = (start, start + size)
    assert set(spans) == set(names), spans
    counts = {name: dict(size=b-a, decoded=0, ldd=0, std=0)
              for name, (a, b) in spans.items()}
    instruction = re.compile(r"^\s*([0-9a-f]+):\t([0-9a-f ]+)\t(\w+)(.*)$")
    with (directory / "avr-objdump.txt").open() as listing:
        for line in listing:
            match = instruction.match(line)
            if not match:
                continue
            address, raw, op, operands = match.groups()
            pc = int(address, 16)
            for name, (start, end) in spans.items():
                if start <= pc < end:
                    row = counts[name]
                    assert pc == start + row["decoded"]
                    row["decoded"] += len(bytes.fromhex(raw))
                    if op in ("ldd", "std") and "Y+" in operands.split(";")[0]:
                        row[op] += 1
    for row in counts.values():
        assert row.pop("decoded") == row["size"]
    counts["total"] = {k: sum(row[k] for row in counts.values())
                       for k in ("size", "ldd", "std")}
    return counts


if __name__ == "__main__":
    before, after = map(Path, sys.argv[1:])
    base, head = count(before), count(after)
    print("PRG linked bytes and static Y-offset instructions", base, head)
    (after / "prg.json").write_text(json.dumps(dict(base=base, head=head), indent=2) + "\n")
    for key in ("size", "ldd", "std"):
        assert head["total"][key] < base["total"][key], key
    dispatch = head["dispatchPrg_NES(unsigned char, int)"]
    assert dispatch["ldd"] == dispatch["std"] == 0, dispatch
