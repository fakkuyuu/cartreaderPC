# SPDX-License-Identifier: GPL-3.0-or-later
"""Check assembled sdCrc32RamGroups machine code in a small AVR subset model.
Usage: python test_avr_binary.py crc.bin (raw .text, not an ELF file).
Not a full AVR emulator or a substitute for hardware/toolchain tests.
"""
import random
import struct
import sys
import zlib
from pathlib import Path

code = Path(sys.argv[1]).read_bytes()
words = struct.unpack('<' + 'H' * (len(code) // 2), code)
rng = random.Random(0x52b17c99)
table = []
for i in range(256):
    c = i
    for _ in range(8):
        c = (c >> 1) ^ (0xedb88320 if c & 1 else 0)
    table.append(c)
table_bytes = struct.pack('<256I', *table)


def run(data, seed, base, src):
    mem = bytearray(0x2200)
    mem[base:base + 1024] = table_bytes
    mem[src:src + len(data)] = data
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    def get16(n):
        return r[n] | r[n+1] << 8
    def put16(n, value):
        r[n], r[n+1] = value & 255, (value >> 8) & 255
    put16(24, src)
    put16(22, len(data) // 4)
    put16(18, seed & 0xffff)
    put16(20, seed >> 16)
    put16(16, base)
    saved = r[2:18] + r[28:30]
    pc = cycles = 0
    carry = zero = False
    reads = 0
    while True:
        w = words[pc]
        pc += 1
        cycles += 1
        d = (w >> 4) & 31
        s = (w & 15) | ((w >> 5) & 16)
        if w & 0xff00 == 0x0100:  # MOVW
            put16(2*((w>>4)&15), get16(2*(w&15)))
        elif w & 0xff00 == 0x9700:  # SBIW
            d = 24 + 2*((w>>4)&3)
            k = (w & 15) | ((w >> 2) & 0x30)
            v = get16(d) - k
            carry, zero = v < 0, (v & 0xffff) == 0
            put16(d, v)
            cycles += 1
        elif w & 0xfc00 in (0xf000, 0xf400):  # BRBS/BRBC, Z only
            assert w & 7 == 1
            take = zero if w & 0xfc00 == 0xf000 else not zero
            if take:
                delta = (w >> 3) & 127
                pc += delta - 128 if delta & 64 else delta
                cycles += 1
        elif w & 0xf000 == 0xe000:  # LDI
            r[16 + ((w>>4)&15)] = (w&15) | ((w>>4)&0xf0)
        elif w & 0xfe0f in (0x900d, 0x9001, 0x8000):  # LD X+, Z+, Z
            addr_reg = 26 if w & 0xfe0f == 0x900d else 30
            addr = get16(addr_reg)
            if addr_reg == 26:
                assert src <= addr < src+len(data)
                reads += 1
            else:
                assert base <= addr < base+1024
            r[d] = mem[addr]
            if w & 0xfe0f != 0x8000:
                put16(addr_reg, addr+1)
            cycles += 1
        elif w & 0xfc00 == 0x2400:  # EOR, CLR
            r[d] ^= r[s]
            zero = r[d] == 0
        elif w & 0xfc00 == 0x9c00:  # MUL
            v = r[d]*r[s]
            put16(0, v)
            zero, carry = v == 0, bool(v & 0x8000)
            cycles += 1
        elif w & 0xfc00 in (0x0c00, 0x1c00):  # ADD, ADC
            v = r[d]+r[s]+int(carry and w & 0xfc00 == 0x1c00)
            r[d] = v & 255
            carry, zero = v > 255, r[d] == 0
        elif w == 0x9508:  # RET (Mega2560 has a 3-byte return address)
            cycles += 4
            break
        else:
            raise AssertionError(f'unhandled word {w:04x} at {pc-1}')
        assert cycles < 100 + len(data)*25
    assert r[1] == 0 and saved == r[2:18]+r[28:30]
    assert reads == len(data) and get16(26) == src+len(data)
    result = get16(22) | get16(24) << 16
    assert result == (zlib.crc32(data, seed ^ 0xffffffff) ^ 0xffffffff)
    return cycles


cases = 0
for size in (0, 4, 8, 12, 16, 28, 256, 508, 512, 516, 1024):
    for low in (0, 1, 2, 3, 127, 253, 255):
        for _ in range(4):
            run(rng.randbytes(size), rng.getrandbits(32), 0x900+low, 0x200+rng.randrange(4))
            cases += 1
for value in range(256):
    run(bytes([value, value^255, 0, 255]), rng.getrandbits(32), 0x9ff, 0x203)
    cases += 1
cycles = run(rng.randbytes(512), 0xffffffff, 0x9ff, 0x203)
print(f'PASS: {cases+1} assembled AVR instruction-model cases; 512-byte routine {cycles} modeled cycles')
