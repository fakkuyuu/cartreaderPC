# SPDX-License-Identifier: GPL-3.0-or-later
"""Limited instruction/SPI model of assembled fused AVR receive/CRC32.
Pass raw .text from SdSpiCrc32Avr.S; not a hardware timing test.
"""
import random
import struct
import sys
import zlib
from pathlib import Path

raw = Path(sys.argv[1]).read_bytes()
words = struct.unpack('<' + 'H' * (len(raw) // 2), raw)
rng = random.Random(0x25608)
table = []
for i in range(256):
    c = i
    for _ in range(8):
        c = (c >> 1) ^ (0xedb88320 if c & 1 else 0)
    table.append(c)
table_bytes = struct.pack('<256I', *table)


def run(data, seed, base, addr, delay, interrupts):
    assert len(data) == 512
    mem = bytearray([0xa5]) * 0x2200
    mem[base:base+1024] = table_bytes
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    def get16(n):
        return r[n] | r[n+1] << 8
    def put16(n, v):
        r[n], r[n+1] = v & 255, (v >> 8) & 255
    put16(24, addr)
    put16(20, seed & 0xffff)
    put16(22, seed >> 16)
    put16(18, base)
    saved = r[2:18] + r[28:30]
    stack = []
    pc = cycles = reads = writes = 0
    done_at = None
    status_read = carry = zero = False
    while True:
        if interrupts and rng.randrange(97) == 0:
            cycles += rng.randrange(1, 180)
        w = words[pc]
        pc += 1
        d = (w >> 4) & 31
        s = (w & 15) | ((w >> 5) & 16)
        cost = 1
        if w & 0xff00 == 0x0100:  # MOVW
            put16(2*((w>>4)&15), get16(2*(w&15)))
        elif w & 0xf000 == 0xe000:  # LDI
            r[16+((w>>4)&15)] = (w&15) | ((w>>4)&0xf0)
        elif w & 0xf800 == 0xb000:  # IN
            io = ((w>>5)&0x30) | (w&15)
            if io == 0x2d:
                ready = done_at is not None and cycles >= done_at
                status_read |= ready
                r[d] = 0x80 if ready else 0
            else:
                assert io == 0x2e and status_read and done_at is not None
                assert cycles >= done_at and reads < writes
                r[d] = data[reads]
                reads += 1
                done_at = None
                status_read = False
        elif w & 0xf800 == 0xb800:  # OUT
            io = ((w>>5)&0x30) | (w&15)
            assert io == 0x2e and r[d] == 255 and done_at is None
            assert writes == reads and writes < 512
            writes += 1
            done_at = cycles + delay
        elif w & 0xfe08 == 0xfe00:  # SBRS, next word is RJMP
            assert words[pc] & 0xf000 == 0xc000
            take = bool(r[d] & (1 << (w&7)))
            pc += int(take)
            cost += int(take)
        elif w & 0xf000 == 0xc000:  # RJMP
            delta = w & 4095
            pc += delta - 4096 if delta & 2048 else delta
            cost = 2
        elif w & 0xfe0f == 0x920d:  # ST X+
            p = get16(26)
            assert addr <= p < addr+512 and p == addr+reads-1
            mem[p] = r[d]
            put16(26, p+1)
            cost = 2
        elif w & 0xfe0f in (0x9001, 0x8000):  # LD Z+, Z
            p = get16(30)
            assert base <= p < base+1024
            r[d] = mem[p]
            if w & 0xfe0f == 0x9001:
                put16(30, p+1)
            cost = 2
        elif w & 0xfc00 == 0x2400:  # EOR / CLR
            r[d] ^= r[s]
            zero = r[d] == 0
        elif w & 0xfc00 == 0x9c00:  # MUL
            v = r[d] * r[s]
            put16(0, v)
            zero, carry = v == 0, bool(v & 0x8000)
            cost = 2
        elif w & 0xfc00 in (0x0c00, 0x1c00):  # ADD/ADC
            v = r[d] + r[s] + int(carry and w & 0xfc00 == 0x1c00)
            r[d] = v & 255
            carry, zero = v > 255, r[d] == 0
        elif w & 0xfe0f == 0x940a:  # DEC
            r[d] = (r[d]-1)&255
            zero = r[d] == 0
        elif w & 0xfc00 == 0xf000:  # BREQ
            assert w & 7 == 1
            delta = (w>>3)&127
            if zero:
                pc += delta-128 if delta&64 else delta
                cost = 2
        elif w & 0xfe0f == 0x920f:  # PUSH
            stack.append(r[d])
            cost = 2
        elif w & 0xfe0f == 0x900f:  # POP
            r[d] = stack.pop()
            cost = 2
        elif w == 0x9508:  # RET (3-byte PC)
            cycles += 5
            break
        else:
            raise AssertionError(f'unhandled {w:04x} at {pc-1}')
        cycles += cost
        assert cycles < 2000000
    assert reads == writes == 512 and done_at is None
    assert not stack and r[1] == 0 and saved == r[2:18]+r[28:30]
    assert get16(26) == addr+512
    assert mem[addr:addr+512] == data
    assert mem[addr-1] == mem[addr+512] == 0xa5
    assert mem[base:base+1024] == table_bytes
    result = get16(22) | get16(24) << 16
    assert result == (zlib.crc32(data, seed ^ 0xffffffff) ^ 0xffffffff)
    return cycles


cases = 0
for delay in (16, 17, 18, 32, 64, 128, 256):
    for base in (0x900, 0x901, 0x97f, 0x9ff):
        for addr in (0x200, 0x201, 0x3ff, 0x1fff):
            for interrupted in (False, True):
                for data in (bytes(512), bytes([255])*512, bytes(range(256))*2, rng.randbytes(512)):
                    run(data, rng.getrandbits(32), base, addr, delay, interrupted)
                    cases += 1
print(f'PASS: {cases} assembled fused instruction/SPI/CRC32 model cases')
for delay in (16, 17, 18, 32, 64, 128, 256):
    cycles = run(rng.randbytes(512), 0xffffffff, 0x9ff, 0x301, delay, False)
    print(f'SPIF {delay} cycles: {cycles} cycles/512 B ({cycles/512:.3f} cycles/B)')
