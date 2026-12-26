"""Compose R34 from pinned R33 and R34 sources in the temporary IDE only."""
from functools import lru_cache
from pathlib import Path
import json
import subprocess as sp

ROOT = Path(__file__).resolve().parents[2]
request = json.loads(Path(__file__).with_name("request.json").read_text())
BASE, HEAD = request["base"], request["candidates"][0]["head"]
FILES = ("CompactText.cpp", "Cart_Reader.ino", "FLASH.ino")
GROUPS = ("common", "menus", "blocks")


@lru_cache(None)
def source(ref, name):
    return sp.check_output(["git", "show", ref + ":Cart_Reader/" + name], cwd=ROOT)


def rewrite(name, old, mode):
    new = source(HEAD, name)
    if mode == "before":
        return old
    if name != "FLASH.ino":
        return new if mode in ("common", "both") else old
    # One continuous range for the shared menu table, timing and dispatch.
    def parts(data):
        a = data.index(b"// General Flash menu items")
        b = data.index(b"   Flash ID\r\n", a)
        return data[:a], data[a:b], data[b:]

    prefix, menus, blocks = parts(old)
    same, new_menus, new_blocks = parts(new)
    assert prefix == same
    return prefix + (new_menus if mode in ("menus", "both") else menus) + (
        new_blocks if mode in ("blocks", "both") else blocks
    )


if __name__ == "__main__":
    paths = sp.check_output(
        ["git", "diff", "--name-only", BASE, "HEAD", "--", "Cart_Reader/", ":!Cart_Reader/data/"],
        cwd=ROOT, text=True
    )
    assert set(paths.splitlines()) == {"Cart_Reader/" + n for n in FILES}
    for name in FILES:
        old = source(BASE, name)
        assert rewrite(name, old, "both") == source("HEAD", name) != old
        assert rewrite(name, old, "before") == old
    print("R34 source groups reproduced.")
