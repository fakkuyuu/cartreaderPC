"""Validate the linked HW3 repair lookup table before packaging the firmware."""

from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def main(tool_dir, elf):
    symbols = subprocess.check_output(
        [tool_dir / "avr-nm.exe", "-S", elf], text=True
    )
    symbol, = (line.split() for line in symbols.splitlines()
               if "gbaRepairCrc32Table" in line)
    address, size = (int(field, 16) for field in symbol[:2])
    if size != 1024 or address + size > 0x10000:
        raise ValueError(f"Repair table outside near flash: {address:#x} + {size}")
    with tempfile.TemporaryDirectory() as temp:
        text = Path(temp) / "text.bin"
        subprocess.run([tool_dir / "avr-objcopy.exe", "-O", "binary", "-j", ".text",
                        elf, text], check=True)
        # The ATmega2560 application .text starts at byte address zero.
        table = struct.unpack_from("<256I", text.read_bytes(), address)
    expected = tuple(zlib.crc32(bytes([i]), 0xffffffff) ^ 0xffffffff for i in range(256))
    if table != expected:
        raise ValueError("Linked CRC32 table differs from the IEEE byte table")
    for block in (b"", b"123456789", bytes(256), bytes([255])*256,
                  bytes(range(256)), bytes(reversed(range(256)))):
        digest = 0xffffffff
        for byte in block:
            digest = (digest >> 8) ^ table[(digest ^ byte) & 255]
        if (digest ^ 0xffffffff) != zlib.crc32(block):
            raise ValueError("Block digest differs from the PC calculation")
    print(f"CRC32: all 256 linked entries and six vectors passed; table at {address:#x}")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
