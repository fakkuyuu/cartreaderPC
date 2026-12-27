"""Compile the actual controller paths side by side with scripted Joybus frames."""
from pathlib import Path
import subprocess as sp
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
BASE = "1d218979c5edfb1d7d7720f42beb7e59a46e0621"


def extract(s):
    a = s.index("// N64 Controller\nstruct {")
    b = s.index("#endif", a)
    i = s.index("void get_button() {")
    j = s.index("\n#endif\n#endif", s.index("void controllerTest_Display()", i))
    return s[a:b] + "bool quit = true;\n" + s[i:j] + "\n#endif\n"


with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    old = sp.check_output(["git", "show", BASE + ":Cart_Reader/N64.ino"], cwd=ROOT).decode().replace("\r\n", "\n")
    new = (ROOT / "Cart_Reader/N64.ino").read_text(encoding="utf-8")
    # Do not change timing-sensitive polling, Joybus or controller pak code.
    def polling(text):
        return text[text.index("void get_button() {"):text.index("  N64_status.stick_y = response[3];")+
                    len("  N64_status.stick_y = response[3];")]
    assert polling(old) == polling(new)
    assert old[old.index("void resetController() {"):] == new[new.index("void resetController() {"):]
    for name, s in [("old", old), ("current", new)]:
        (d / (name + ".h")).write_text(extract(s), encoding="utf-8")
    sp.run(["g++", "-std=gnu++11", "-Os", "-Wall", "-Werror", "-fsigned-char", "-I", d,
            "-I", ROOT / "Cart_Reader", "-I", ROOT / ".github/scripts/pc136-host",
            HERE / "controller.cpp", ROOT / "Cart_Reader/CompactText.cpp", "-o", d / "test"], check=True)
    sp.run([d / "test"], check=True, timeout=30)
