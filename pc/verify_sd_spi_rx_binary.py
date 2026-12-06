# SPDX-License-Identifier: GPL-3.0-or-later
"""Limited instruction/SPI model, not hardware or a full AVR emulator.
Pass the raw .text bytes of assembled SdSpiRxAvr.S as argv[1].
"""
import random
import struct
import sys
from pathlib import Path

raw = Path(sys.argv[1]).read_bytes()
words = struct.unpack('<' + 'H' * (len(raw) // 2), raw)
rng = random.Random(0x2560)


def run(data, addr, ready_cycles, interrupts):
    assert len(data) == 512
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    r[24], r[25] = addr & 255, addr >> 8
    saved = r[2:18] + r[28:30]
    memory = bytearray([0xa5]) * 0x2200
    pc = cycles = writes = reads = 0
    done_at = None
    status_read = False
    zero = False
    while True:
        if interrupts and rng.randrange(97) == 0:
            cycles += rng.randrange(1, 180)
        w = words[pc]
        pc += 1
        d = (w >> 4) & 31
        if w & 0xff00 == 0x0100:  # MOVW
            d, s = 2*((w>>4)&15), 2*(w&15)
            r[d:d+2] = r[s:s+2]
            cost = 1
        elif w & 0xf000 == 0xe000:  # LDI
            r[16+((w>>4)&15)] = (w&15) | ((w>>4)&0xf0)
            cost = 1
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
            cost = 1
        elif w & 0xf800 == 0xb800:  # OUT
            io = ((w>>5)&0x30) | (w&15)
            assert io == 0x2e and r[d] == 255 and done_at is None
            assert writes == reads and writes < 512
            writes += 1
            done_at = cycles + ready_cycles
            cost = 1
        elif w & 0xfe08 == 0xfe00:  # SBRS (skip one-word RJMP)
            assert words[pc] & 0xf000 == 0xc000
            take = bool(r[d] & (1 << (w&7)))
            pc += int(take)
            cost = 1 + int(take)
        elif w & 0xf000 == 0xc000:  # RJMP
            delta = w & 4095
            pc += delta - 4096 if delta & 2048 else delta
            cost = 2
        elif w & 0xfe0f == 0x920d:  # ST X+
            p = r[26] | r[27]<<8
            assert addr <= p < addr+512 and p == addr+reads-1
            memory[p] = r[d]
            r[26], r[27] = (p+1)&255, (p+1)>>8
            cost = 2
        elif w & 0xfe0f == 0x940a:  # DEC
            r[d] = (r[d]-1)&255
            zero = r[d] == 0
            cost = 1
        elif w & 0xfc00 == 0xf000:  # BREQ
            assert w & 7 == 1
            delta = (w>>3)&127
            if zero:
                pc += delta-128 if delta&64 else delta
            cost = 1 + int(zero)
        elif w == 0:  # NOP
            cost = 1
        elif w == 0x9508:  # RET, 3-byte return address
            cycles += 5
            break
        else:
            raise AssertionError(f'unhandled {w:04x} at {pc-1}')
        cycles += cost
        assert cycles < 2000000
    assert writes == reads == 512 and done_at is None
    assert r[1] == 0 and saved == r[2:18] + r[28:30]
    assert memory[addr:addr+512] == data
    assert memory[addr-1] == memory[addr+512] == 0xa5
    assert r[26] | r[27]<<8 == addr+512
    return cycles


cases = 0
for delay in (16, 17, 18, 32, 64, 128, 256):
    for addr in (0x200, 0x201, 0x2ff, 0x300, 0x3ff, 0x1fff):
        for interrupted in (False, True):
            for data in (bytes(512), bytes([255])*512, bytes(range(256))*2,
                         rng.randbytes(512)):
                run(data, addr, delay, interrupted)
                cases += 1
print(f'PASS: {cases} assembled SPI receive model cases')
for delay in (16, 17, 18, 32, 64, 128, 256):
    cycles = run(rng.randbytes(512), 0x301, delay, False)
    print(f'SPIF ready after {delay} cycles: {cycles} cycles/512 B ({cycles/512:.3f} cycles/B)')
