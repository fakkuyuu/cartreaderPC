"""Run the production lookup, decoder and outputs against the R31 mock sinks."""
from pathlib import Path
import json
import re
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SRC = ROOT / "Cart_Reader"


def exercise(board):
    text = "\n".join(p.read_text(encoding="utf-8") for p in SRC.glob("*.ino"))
    literals = re.findall(r'UI_TEXT\((".*?")\)', text)
    shared = re.findall(r'UI_SHARED\((\w+)\)', text)
    assert text.count("UI_TEXT(") == len(literals) > 300
    assert text.count("UI_SHARED(") == len(shared) > 100
    cases = set(literals)
    for n in range(8):
        for tail in ["", "".join(map(chr, range(32, 127))), " detected", "...", ": ", "erified OK", "FLASHROM"]:
            cases.add(json.dumps(" " * n + tail))
    tests = [f"check(UI_TEXT({s}), {s});" for s in sorted(cases)]
    tests += [f"check(UI_SHARED({s}), SharedFlashText::{s});" for s in sorted(set(shared))]
    labels = re.findall(r'(UI_(?:SHARED_)?LABEL)\((chip\w+), (.+?)\);', text)
    assert len(labels) == 24
    for macro, name, value in labels:
        expected = ("SharedFlashText::" if "SHARED" in macro else "") + value
        tests.append(f"{macro}({name}, {value}); check(UI_LABEL_PTR(&{name}), {expected});")

    fixture = (HERE.parent / "pc136-size-31/offline/events.cpp").read_text()
    fixture = fixture.replace("#define FS(x) (x)", "#define FS(x) reinterpret_cast<const char*>(x)")
    fixture = fixture.replace("#define HW3", "#define HW5" if board == "HW5" else "#define HW3")
    fixture = fixture.replace("static void check(const PackedUi::PackedMessage* message,",
                              "template<class T> static void check(T message,")
    fixture = fixture.replace("emitMessage(display, message);", "emitMessage(display, locate(message));")
    sinks = "#if defined(PC136_UI_PAGES)\n" + (HERE / "sinks.inc").read_text() + "#endif\n"
    fixture = fixture.replace("int main() {", sinks + "\nint main() {")
    fixture = fixture.replace("  checkOutputs();", (HERE / "outputs.inc").read_text())
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)
        (path / "messages.inc").write_text("\n".join(tests))
        (path / "test.cpp").write_text(fixture)
        flags = ["-DPC136_UI_PAGES", "-Dpgm_read_ptr(p)=(*(p))"] if board in ("HW3", "HW5") else []
        if board == "small":
            flags = ["-DSMALL"]
        if board == "disabled":
            flags = ["-DPC136_DISABLE_AUTO_OPTIMIZE"]
        sp.run(["g++", "-std=gnu++11", "-Os", "-Wall", "-Werror", "-I", SRC, "-I",
                ROOT / ".github/scripts/pc136-host", *flags, path / "test.cpp", "-o", path / "test"], check=True)
        sp.run([path / "test"], check=True, timeout=45)
    print(board, len(tests), "message and chip-label tests passed")


if __name__ == "__main__":
    for mode in sys.argv[1:] or ("HW3", "HW5", "ordinary", "small", "disabled"):
        exercise(mode)
