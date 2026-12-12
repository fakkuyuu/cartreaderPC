# SPDX-License-Identifier: GPL-3.0-or-later
"""Limited model of the assembled aligned CRC/SPI routine, not hardware.
Usage: python verify_sd_spi_crc_aligned.py aligned.bin [original.bin]
"""
import random
import struct
import sys
import zlib
from pathlib import Path

rng = random.Random(0x256014)
table = []
for i in range(256):
    c = i
    for _ in range(8):
        c = (c >> 1) ^ (0xedb88320 if c & 1 else 0)
    table.append(c)
table_bytes = struct.pack('<256I', *table)

def run(words, data, seed, base, addr, delay, interrupts):
    mem = bytearray([0xa5]) * 0x2200
    mem[base:base+1024] = table_bytes
    before = bytes(mem)
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    def get16(n): return r[n] | (r[n+1] << 8)
    def put16(n, v): r[n], r[n+1] = v & 255, (v >> 8) & 255
    put16(24, addr)
    put16(20, seed & 0xffff)
    put16(22, seed >> 16)
    put16(18, base)
    saved = r[2:18] + r[28:30]
    stack = []
    pc = cycles = reads = writes = stored = 0
    done = None
    ready_read = carry = zero = False
    while True:
        if interrupts and rng.randrange(97) == 0:
            cycles += rng.randrange(1,180)
        w = words[pc]; pc += 1
        d = (w>>4)&31; s = (w&15)|((w>>5)&16)
        cost = 1
        if w & 0xff00 == 0x0100: # MOVW
            put16(2*((w>>4)&15),get16(2*(w&15)))
        elif w & 0xf000 == 0xe000: # LDI
            r[16+((w>>4)&15)] = (w&15)|((w>>4)&0xf0)
        elif w & 0xf800 == 0xb000: # IN
            io = ((w>>5)&0x30)|(w&15)
            if io == 0x2d:
                ready = done is not None and cycles >= done
                ready_read |= ready
                r[d] = 0x80 if ready else 0
            else:
                assert io == 0x2e and ready_read and done is not None and cycles >= done
                assert reads < writes and reads < 512
                r[d] = data[reads]; reads += 1
                done = None; ready_read = False
        elif w & 0xf800 == 0xb800: # OUT
            assert ((w>>5)&0x30)|(w&15) == 0x2e
            assert r[d] == 255 and done is None and writes == reads and writes < 512
            writes += 1; done = cycles + delay
        elif w & 0xfe08 == 0xfe00: # SBRS (skip one-word RJMP)
            assert words[pc] & 0xf000 == 0xc000
            if r[d] & (1<<(w&7)):
                pc += 1; cost = 2
        elif w & 0xf000 == 0xc000: # RJMP
            n = w&4095; pc += n-4096 if n&2048 else n; cost = 2
        elif w & 0xfe0f == 0x920d: # ST X+
            p = get16(26)
            assert p == addr+stored and stored == reads-1 and stored < 512
            mem[p] = r[d]; put16(26,p+1); stored += 1; cost = 2
        elif w & 0xfe0f in (0x9001,0x8000): # LD Z+, Z
            p = get16(30)
            assert base <= p < base+1024
            r[d] = mem[p]
            if w & 0xfe0f == 0x9001: put16(30,p+1)
            cost = 2
        elif w & 0xfc00 == 0x2400: # EOR/CLR
            r[d] ^= r[s]; zero = r[d] == 0
        elif w & 0xfc00 == 0x9c00: # MUL
            v = r[d]*r[s]; put16(0,v); zero = v==0; carry = bool(v&0x8000); cost = 2
        elif w & 0xfc00 in (0x0c00,0x1c00): # ADD/ADC
            v = r[d]+r[s]+int(carry and w & 0xfc00 == 0x1c00)
            r[d] = v&255; carry = v>255; zero = r[d]==0
        elif w & 0xfe0f == 0x940a: # DEC
            r[d] = (r[d]-1)&255; zero = r[d]==0
        elif w & 0xfc07 == 0xf001: # BREQ
            n = (w>>3)&127
            if zero: pc += n-128 if n&64 else n; cost = 2
        elif w & 0xfe0f == 0x920f: # PUSH
            stack.append(r[d]); cost = 2
        elif w & 0xfe0f == 0x900f: # POP
            r[d] = stack.pop(); cost = 2
        elif w == 0x9508: # RET (3-byte PC)
            cycles += 5; break
        else: raise AssertionError(f'unhandled {w:04x} at {pc-1}')
        cycles += cost
        assert cycles < 2000000 and 0 <= pc < len(words)
    assert reads == writes == stored == 512 and done is None
    assert not stack and r[1]==0 and saved==r[2:18]+r[28:30]
    assert get16(26) == addr+512
    assert mem[addr:addr+512] == data
    assert mem[:addr] == before[:addr] and mem[addr+512:] == before[addr+512:]
    assert get16(22) | (get16(24)<<16) == (zlib.crc32(data,seed^0xffffffff)^0xffffffff)
    return cycles

def load(path):
    raw = Path(path).read_bytes()
    return struct.unpack('<'+'H'*(len(raw)//2),raw)

words = load(sys.argv[1])
old = load(sys.argv[2]) if len(sys.argv)>2 else None
cases = 0
for delay in (16,17,18,32,64,128,256):
    for base in (0x200,0x700,0x900,0x1d00):
        for addr in (0x1201,0x13ff,0x1400,0x1701):
            for irq in (False,True):
                for data in (bytes(512),bytes([255])*512,bytes(range(256))*2,rng.randbytes(512)):
                    run(words,data,rng.getrandbits(32),base,addr,delay,irq)
                    cases += 1
print(f'PASS: {cases} assembled aligned CRC/SPI cases, {2*len(words)} bytes')
for delay in (16,17,18,32,64,128,256):
    data = rng.randbytes(512)
    cycles = run(words,data,0xffffffff,0x900,0x1400,delay,False)
    baseline = run(old,data,0xffffffff,0x900,0x1400,delay,False) if old else None
    print(f'SPIF {delay} cycles: {cycles} cycles/512 B ({cycles/512:.3f}/B), original={baseline}')
