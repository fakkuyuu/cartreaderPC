"""Keep the historical 101 keys stable and add both standalone programmer profiles."""

from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pc136-size-18"))
from sweep import plan, configure, CONFIG, USUAL


def rows():
    original = plan()
    assert len(original) == 101
    for board in ("HW3", "HW5"):
        spec = dict(
            key=f"usual-{board}-programmer-1",
            board=board,
            flash=True,
            systems=sorted(USUAL | {"FLASH8", "FLASH16"}),
        )
        config = configure(spec, CONFIG)
        assert all("\n#define ENABLE_" + flag + "\n" in config for flag in ("FLASH", "FLASH8", "FLASH16"))
        original.append(spec)
    return original
