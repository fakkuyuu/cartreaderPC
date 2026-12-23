"""Compare the new HW3 driver to the actual unmodified portable Si5351 library."""
from pathlib import Path
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
lib = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as temp:
    exe = Path(temp) / "clock.exe"
    args = ["g++", "-std=gnu++11", "-Os", "-flto", "-I" + str(here / "mock"),
            "-I" + str(root / ".github/scripts/pc136-host"), "-I" + str(root / "Cart_Reader"),
            "-I" + str(lib), str(here / "clock.cpp")]
    subprocess.run([*args, "-DHW3", str(lib / "si5351.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True, timeout=30)
    for flags in (["-DHW3", "-DOPTION_CLOCKGEN_CALIBRATION"],
                  ["-DHW3", "-DOPTION_CLOCKGEN_USE_CALIBRATION"], ["-DHW5"], ["-DHW3", "-O0"]):
        subprocess.run([*args, "-DEXPECT_FULL", *flags, "-fsyntax-only"], check=True)
    print("PASS: calibrated, correction-file, HW5 and unoptimized builds retain Etherkit")
