"""Compare AVR register traffic with the bundled Etherkit driver and Wire traces."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
clock = here.parent / "pc136-size-14"
root = here.parents[1]
lib = Path(sys.argv[1]).resolve()
sp.run([sys.executable, clock / "check-clock.py", lib], check=True)
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "compare.exe"
    args = ["g++", "-std=gnu++11", "-Os", "-flto", "-DPC136_READER_BUS",
            "-I", here / "mock", "-I", clock / "mock", "-I", root / ".github/scripts/pc136-host",
            "-I", root / "Cart_Reader", "-I", lib]
    for board in ["HW3", "HW5"]:
        sp.run([*args, "-D" + board, clock / "clock.cpp", lib / "si5351.cpp", "-o", exe], check=True)
        sp.run([exe], check=True, timeout=30)
    sp.run([*args, here / "faults.cpp", "-o", exe], check=True)
    sp.run([exe], check=True, timeout=5)
    print("PASS address NACK, data NACK, arbitration loss, failed read and recovery")
