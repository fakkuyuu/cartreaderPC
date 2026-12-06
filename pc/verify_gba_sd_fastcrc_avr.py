# SPDX-License-Identifier: GPL-3.0-or-later
"""Model actual assembled AVR FASTCRC functions, not real hardware.
Usage: python verify_gba_sd_fastcrc_avr.py flash.bin send.bin
"""
import random
import struct
import sys
import zlib
from pathlib import Path

rng = random.Random(0x256021)
def load(path):
    raw = Path(path).read_bytes()
    return struct.unpack('<'+'H'*(len(raw)//2), raw)

table = []
for i in range(256):
    c = i
    for _ in range(8):
        c = (c >> 1) ^ (0xedb88320 if c & 1 else 0)
    table.append(c)
table_bytes = struct.pack('<256I', *table)

def signed(v, n):
    return v-(1<<n) if v & (1<<(n-1)) else v

def run(words, source, rom, seed, base, src, dst, delay, irq, fused):
    mem = bytearray([0xa5])*0x2200
    mem[src:src+512] = source
    before = bytes(mem)
    flash = bytearray([0x5a])*65536
    flash[base:base+1024] = table_bytes
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    def ptr(n): return r[n] | (r[n+1]<<8)
    def put(n,v): r[n],r[n+1]=v&255,(v>>8)&255
    put(24,src)
    if fused:
        put(22,dst); put(18,seed); put(20,seed>>16); put(16,base)
    else:
        put(20,seed); put(22,seed>>16); put(18,base)
    saved=r[2:18]+r[28:30]
    stack=[]
    pc=cycles=loaded=stored=sent=completed=edges=lookups=0
    done=low=None
    high=-100
    other=rng.randrange(256)&0xb7
    ph=other|0x40
    ready_read=upper=lower=carry=zero=False
    while True:
        if irq and rng.randrange(97)==0: cycles+=rng.randrange(1,180)
        w=words[pc]; pc+=1
        d=(w>>4)&31; s=(w&15)|((w>>5)&16)
        cost=1
        if w&0xff00==0x0100: put(2*((w>>4)&15),ptr(2*(w&15)))
        elif w&0xf000==0xe000: r[16+((w>>4)&15)]=((w>>4)&0xf0)|(w&15)
        elif w&0xfe0f==0x900d:
            assert ptr(26)==src+loaded and loaded<512
            r[d]=mem[ptr(26)]; put(26,ptr(26)+1); loaded+=1; cost=2
        elif w&0xfe0f in (0x9004,0x9005):
            p=ptr(30); assert base<=p<base+1024
            r[d]=flash[p]; lookups+=1; cost=3
            if w&0xfe0f==0x9005: put(30,p+1)
        elif w&0xfe0f==0x9209:
            assert fused and ptr(28)==dst+stored and stored<512 and upper and lower
            assert stored//2==edges
            mem[ptr(28)]=r[d]; put(28,ptr(28)+1); stored+=1; cost=2
        elif w&0xf800==0xb800:
            assert fused and (((w>>5)&0x30)|(w&15))==0x2e
            if done is not None:
                assert ready_read and cycles>=done
                completed+=1
            assert sent<512 and r[d]==source[sent]
            done=cycles+(delay if isinstance(delay,int) else delay[sent])
            sent+=1; ready_read=False
        elif w&0xf800==0xb000:
            assert fused
            io=((w>>5)&0x30)|(w&15)
            if io==0x2d:
                ready=done is not None and cycles>=done
                ready_read|=ready; r[d]=0x80 if ready else 0
            elif io==0x2e:
                assert sent==512 and ready_read and done is not None and cycles>=done
                completed+=1; done=None; ready_read=False; r[d]=0xff
            else:
                assert io==0x0f and low is not None and cycles-low>=4
                assert upper and not lower and edges<256 and sent==2*edges+1
                r[d]=rom[2*edges]; lower=True
        elif w&0xfe0f==0x9000:
            assert fused
            a=words[pc]; pc+=1; cost=2
            if a==0x102: r[d]=ph
            else:
                assert a==0x106 and low is not None and cycles-low>=4
                assert not upper and edges<256 and sent==2*edges+1
                r[d]=rom[2*edges+1]; upper=True
        elif w&0xfe0f==0x9200:
            a=words[pc]; pc+=1; cost=2
            assert fused and a==0x102 and r[d]&0xbf==other
            if ph&0x40:
                assert not r[d]&0x40 and cycles-high>=4 and low is None
                assert sent==2*edges+1 and stored==2*edges
                low=cycles+2; upper=lower=False
            else:
                assert r[d]&0x40 and upper and lower and stored==2*(edges+1)
                assert sent==2*edges+1
                low=None; high=cycles+2; edges+=1
            ph=r[d]
        elif w&0xf000 in (0x6000,0x7000):
            d=16+((w>>4)&15); k=((w>>4)&0xf0)|(w&15)
            r[d]=r[d]|k if w&0xf000==0x6000 else r[d]&k; zero=r[d]==0
        elif w&0xfc00==0x2400: r[d]^=r[s]; zero=r[d]==0
        elif w&0xfc00==0x9c00:
            v=r[d]*r[s]; put(0,v); zero=v==0; carry=bool(v&0x8000); cost=2
        elif w&0xfc00 in (0x0c00,0x1c00):
            v=r[d]+r[s]+int(carry and w&0xfc00==0x1c00)
            r[d]=v&255; carry=v>255; zero=r[d]==0
        elif w&0xfe0f==0x940a: r[d]=(r[d]-1)&255; zero=r[d]==0
        elif w&0xfe08==0xfe00:
            assert words[pc]&0xf000==0xc000
            if r[d]&(1<<(w&7)): pc+=1; cost=2
        elif w&0xf000==0xc000: pc+=signed(w&0xfff,12); cost=2
        elif w&0xfc07 in (0xf001,0xf401):
            if zero==(w&0xfc07==0xf001): pc+=signed((w>>3)&127,7); cost=2
        elif w&0xfe0f==0x920f: stack.append(r[d]); cost=2
        elif w&0xfe0f==0x900f: r[d]=stack.pop(); cost=2
        elif w==0x9508: cycles+=5; break
        else: raise AssertionError(f'unhandled {w:04x} at {pc-1}')
        cycles+=cost
        assert cycles<2000000 and 0<=pc<len(words)
    assert loaded==512 and lookups==2048 and ptr(26)==src+512
    assert not stack and r[1]==0 and saved==r[2:18]+r[28:30]
    assert ptr(22)|(ptr(24)<<16)==zlib.crc32(source,seed^0xffffffff)^0xffffffff
    if fused:
        assert (sent,completed,stored,edges)==(512,512,512,256)
        assert done is None and low is None and ph==other|0x40 and cycles-high>=4
        assert mem[dst:dst+512]==rom
        assert mem[:dst]==before[:dst] and mem[dst+512:]==before[dst+512:]
    else:
        assert mem==before and sent==stored==edges==0
    return cycles

flash,send=map(load,sys.argv[1:3])
plain_cases=fused_cases=0
for i in range(64):
    src,dst=(0x203,0x1801) if i%2 else (0x1801,0x203)
    source=(bytes(512),bytes([255])*512,bytes(range(256))*2,rng.randbytes(512))[i%4]
    rom=rng.randbytes(512); seed=rng.getrandbits(32)
    base=(0x100,0x1234,0x70ff,0xfc00)[i%4]
    run(flash,source,rom,seed,base,src,dst,16,bool(i&4),False); plain_cases+=1
    for delay in (16,17,32,64,128,256,[16+(j%2) for j in range(512)]):
        run(send,source,rom,seed,base,src,dst,delay,bool(i&4),True); fused_cases+=1
print(f'PASS: {plain_cases} Flash-only and {fused_cases} fused AVR binary cases')
for delay in (16,17,32,64):
    data=rng.randbytes(512); rom=rng.randbytes(512)
    p=run(flash,data,rom,0xffffffff,0x1234,0x203,0x1801,delay,False,False)
    f=run(send,data,rom,0xffffffff,0x1234,0x203,0x1801,delay,False,True)
    print(f'SPIF {delay}: plain={p}, fused={f} cycles/512 B')
