# SPDX-License-Identifier: GPL-3.0-or-later
"""Limited AVR instruction/SPI/GPIO model of the assembled phase 11 .text.
Usage: python verify_gba_sd_write_avr.py burst.bin
Not an electrical test, full AVR emulator or Arduino build.
"""
import random
import struct
import sys
from pathlib import Path

raw = Path(sys.argv[1]).read_bytes()
words = struct.unpack('<' + 'H' * (len(raw) // 2), raw)
rng = random.Random(0x256011)


def signed(value, bits):
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


def run(source, rom, src, dst, delay, interrupts):
    mem = bytearray([0xa5]) * 0x2200
    mem[src:src+512] = source
    initial = bytes(mem)
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    saved = r[1:18] + r[28:30]

    def get16(n):
        return r[n] | (r[n+1] << 8)

    def put16(n, val):
        r[n], r[n+1] = val & 255, (val >> 8) & 255

    put16(24, src)
    put16(22, dst)
    pc = cycles = clocks = received = fetched = stored = edges = 0
    done_at = low_at = None
    high_at = -100
    other = rng.randrange(256) & 0xb7  # CS low, RD high; retain others
    ph = other | 0x40
    status_read = zero = upper = lower = False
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
        elif w & 0xfc00 == 0x2400:  # EOR / CLR
            r[d] ^= r[s]
            zero = r[d] == 0
        elif w & 0xfe0f == 0x900d:  # LD X+
            a = get16(26)
            assert a == src + fetched and fetched < 512
            r[d] = mem[a]
            put16(26, a+1)
            fetched += 1
            cost = 2
        elif w & 0xfe0f == 0x9201:  # ST Z+
            a = get16(30)
            assert a == dst + stored and stored < 512 and ph & 0x40
            mem[a] = r[d]
            put16(30, a+1)
            stored += 1
            cost = 2
        elif w & 0xf800 == 0xb800:  # OUT SPDR
            assert ((w>>5)&0x30)|(w&15) == 0x2e
            assert done_at is None and clocks < 512
            assert r[d] == source[clocks]
            clocks += 1
            done_at = cycles + delay
            status_read = False
        elif w & 0xf800 == 0xb000:  # IN
            io = ((w>>5)&0x30)|(w&15)
            if io == 0x2d:
                ready = done_at is not None and cycles >= done_at
                status_read |= ready
                r[d] = 0x80 if ready else 0
            elif io == 0x2e:
                assert status_read and done_at is not None and cycles >= done_at
                done_at = None
                status_read = False
                received += 1
                r[d] = 0xff
            else:
                assert io == 0x0f and low_at is not None and not lower
                assert cycles - low_at >= 4 and edges < 256
                assert upper and clocks == 2*edges+1
                r[d] = rom[2*edges]
                lower = True
        elif w & 0xfe0f == 0x9000:  # LDS
            a = words[pc]
            pc += 1
            if a == 0x102:
                r[d] = ph
            else:
                assert a == 0x106 and low_at is not None and not upper
                assert cycles - low_at >= 4 and edges < 256
                assert clocks == 2*edges+1
                r[d] = rom[2*edges+1]
                upper = True
            cost = 2
        elif w & 0xfe0f == 0x9200:  # STS PORTH
            a = words[pc]
            pc += 1
            assert a == 0x102 and (r[d] & 0xbf) == other
            if ph & 0x40:
                assert not (r[d] & 0x40) and cycles - high_at >= 4
                assert low_at is None and clocks == 2*edges+1
                low_at = cycles + 2
                upper = lower = False
            else:
                assert r[d] & 0x40 and upper and lower
                assert clocks == 2*edges+2
                low_at = None
                high_at = cycles + 2
                edges += 1
            ph = r[d]
            cost = 2
        elif w & 0xf000 in (0x6000, 0x7000):  # ORI / ANDI
            d = 16 + ((w>>4)&15)
            k = ((w>>4)&0xf0)|(w&15)
            r[d] = r[d] | k if w & 0xf000 == 0x6000 else r[d] & k
            zero = r[d] == 0
        elif w & 0xfe0f == 0x940a:  # DEC
            r[d] = (r[d]-1) & 255
            zero = r[d] == 0
        elif w & 0xfe08 == 0xfe00:  # SBRS (one-word RJMP follows)
            if r[d] & (1 << (w&7)):
                pc += 1
                cost = 2
        elif w & 0xf000 == 0xc000:  # RJMP
            pc += signed(w&0xfff, 12)
            cost = 2
        elif w & 0xfc07 == 0xf001:  # BREQ
            if zero:
                pc += signed((w>>3)&0x7f, 7)
                cost = 2
        elif w == 0:  # NOP
            pass
        elif w == 0x9508:  # RET
            cycles += 4
            break
        else:
            raise AssertionError(hex(w))
        cycles += cost
        assert cycles < 1000000 and 0 <= pc < len(words)
    assert (clocks, received, fetched, stored, edges) == (512,512,512,512,256)
    assert done_at is None and low_at is None and ph == other | 0x40
    assert r[1:18] + r[28:30] == saved
    assert mem[dst:dst+512] == rom
    assert mem[:dst] == initial[:dst] and mem[dst+512:] == initial[dst+512:]
    assert cycles - high_at >= 4
    return cycles


cases = 0
for delay in (16, 17, 32, 64, 128, 256):
    for irq in (False, True):
        for i in range(16):
            source = bytes(rng.randrange(256) for _ in range(512))
            rom = bytes(rng.randrange(256) for _ in range(512))
            src = rng.randrange(0x200, 0xd00)
            dst = rng.randrange(0x1000, 0x1e00)
            if i & 1:
                src, dst = dst, src
            cycles = run(source, rom, src, dst, delay, irq)
            if i == 0 and not irq:
                print('SPI delay=%d: %d cycles, %.3f cycles/byte' % (delay, cycles, cycles/512))
            cases += 1
print('PASS: %d assembled instruction/SPI/GPIO model cases, %d bytes' % (cases, len(raw)))
