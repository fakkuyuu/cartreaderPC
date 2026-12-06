# SPDX-License-Identifier: GPL-3.0-or-later
"""Limited instruction/SPI model of phase 18 assembled .text. Not hardware.
Usage: python verify_gba_sd_write_scheduled_avr.py scheduled.bin fast.bin
SPIF clears on SPSR-ready read followed by a SPDR read OR write.
"""
import random
import struct
import sys
from pathlib import Path

def load(path):
    raw = Path(path).read_bytes()
    return struct.unpack('<' + 'H' * (len(raw)//2), raw)

words = load(sys.argv[1])
old = load(sys.argv[2])
rng = random.Random(0x256012)

def signed(x, n):
    return x - (1 << n) if x & (1 << (n-1)) else x

def run(words, source, rom, src, dst, delay, irq):
    mem = bytearray([0xa5]) * 0x2200
    mem[src:src+512] = source
    before = bytes(mem)
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    saved = r[1:18] + r[28:30]
    def ptr(n): return r[n] | (r[n+1]<<8)
    def put(n, v): r[n], r[n+1] = v&255, v>>8
    put(24, src); put(22, dst)
    pc = cycles = sent = completed = loaded = stored = edges = 0
    done = low = None
    high = -100
    other = rng.randrange(256) & 0xb7
    ph = other | 0x40
    ready_read = upper = lower = z = False
    while True:
        if irq and rng.randrange(97)==0: cycles += rng.randrange(1,180)
        w = words[pc]; pc += 1
        d = (w>>4)&31; s = (w&15)|((w>>5)&16)
        c = 1
        if w & 0xff00 == 0x0100: # MOVW
            put(2*((w>>4)&15),ptr(2*(w&15)))
        elif w & 0xf000 == 0xe000: # LDI
            r[16+((w>>4)&15)] = ((w>>4)&0xf0)|(w&15)
        elif w & 0xfe0f == 0x900d: # LD X+
            assert ptr(26)==src+loaded and loaded<512
            r[d]=mem[ptr(26)]; put(26,ptr(26)+1); loaded+=1; c=2
        elif w & 0xfe0f == 0x9201: # ST Z+
            assert ptr(30)==dst+stored and stored<512 and upper and lower
            assert stored//2==edges-(low is None)
            mem[ptr(30)]=r[d]; put(30,ptr(30)+1); stored+=1; c=2
        elif w & 0xf800 == 0xb800: # OUT SPDR: write clears SPIF after SPSR read
            assert (((w>>5)&0x30)|(w&15)) == 0x2e
            if done is not None:
                assert ready_read and cycles>=done
                completed+=1
            assert sent<512 and r[d]==source[sent]
            done=cycles+(delay if isinstance(delay,int) else delay[sent])
            sent+=1; ready_read=False
        elif w & 0xf800 == 0xb000: # IN
            io=((w>>5)&0x30)|(w&15)
            if io==0x2d:
                ready=done is not None and cycles>=done
                ready_read |= ready; r[d]=0x80 if ready else 0
            elif io==0x2e:
                assert sent==512 and ready_read and done is not None and cycles>=done
                completed+=1; done=None; ready_read=False; r[d]=0xff
            else:
                assert io==0x0f and low is not None and cycles-low>=4
                assert upper and not lower and edges<256 and sent==2*edges+1
                r[d]=rom[2*edges]; lower=True
        elif w & 0xfe0f == 0x9000: # LDS
            a=words[pc]; pc+=1; c=2
            if a==0x102: r[d]=ph
            else:
                assert a==0x106 and low is not None and cycles-low>=4
                assert not upper and edges<256 and sent==2*edges+1
                r[d]=rom[2*edges+1]; upper=True
        elif w & 0xfe0f == 0x9200: # STS PORTH
            a=words[pc]; pc+=1; c=2
            assert a==0x102 and r[d]&0xbf==other
            if ph&0x40:
                assert not r[d]&0x40 and cycles-high>=4 and low is None
                assert sent==2*edges+1 and stored==2*edges
                low=cycles+2; upper=lower=False
            else:
                assert r[d]&0x40 and upper and lower and stored in (2*edges,2*(edges+1))
                assert sent==2*edges+2
                low=None; high=cycles+2; edges+=1
            ph=r[d]
        elif w & 0xf000 in (0x6000,0x7000): # ORI / ANDI
            d=16+((w>>4)&15); k=((w>>4)&0xf0)|(w&15)
            r[d]=r[d]|k if w&0xf000==0x6000 else r[d]&k; z=r[d]==0
        elif w & 0xfe0f == 0x940a: # DEC
            r[d]=(r[d]-1)&255; z=r[d]==0
        elif w & 0xfe08 == 0xfe00: # SBRS, next is one-word RJMP
            if r[d]&(1<<(w&7)): pc+=1; c=2
        elif w & 0xf000 == 0xc000: # RJMP
            pc+=signed(w&0xfff,12); c=2
        elif w & 0xfc07 == 0xf001: # BREQ
            if z: pc+=signed((w>>3)&0x7f,7); c=2
        elif w==0: pass
        elif w==0x9508:
            cycles+=5; break
        else: raise AssertionError(hex(w))
        cycles+=c
        assert cycles<1000000 and 0<=pc<len(words)
    assert (sent,completed,loaded,stored,edges)==(512,512,512,512,256)
    assert done is None and low is None and ph==other|0x40 and cycles-high>=4
    assert r[1:18]+r[28:30]==saved
    assert mem[dst:dst+512]==rom
    assert mem[:dst]==before[:dst] and mem[dst+512:]==before[dst+512:]
    if words is not old:
        assert r[24] in (0,1)
        if delay==16: assert r[24]==1
        if not irq and delay!=16: assert r[24]==0
    return cycles

cases=0
for delay in (16,17,18,32,64,128,256, [16+(i%2) for i in range(512)], [16 if i<257 else 17 for i in range(512)]):
    for irq in (False,True):
        for i in range(16):
            source=bytes(rng.randrange(256) for _ in range(512))
            rom=bytes(rng.randrange(256) for _ in range(512))
            src=rng.randrange(0x200,0xd00); dst=rng.randrange(0x1000,0x1e00)
            if i&1: src,dst=dst,src
            cycles=run(words,source,rom,src,dst,delay,irq)
            if i==0 and not irq:
                baseline=run(old,source,rom,src,dst,delay,False)
                label=delay if isinstance(delay,int) else 'mixed'
                print(f'SPI delay={label}: {cycles} cycles/512 B, previous={baseline}, delta={cycles-baseline}')
                if delay==16: assert cycles<baseline-500
                if delay==17: assert cycles<=baseline+16
            cases+=1
print(f'PASS: {cases} assembled SPI/GPIO cases, {len(words)*2} bytes')
