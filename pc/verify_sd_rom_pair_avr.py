#!/usr/bin/env python3
"""Instruction model for the assembled phase 28 GB/MD/N64 kernels.
Usage: python verify_sd_rom_pair_avr.py pair.o
Not a physical cartridge or SD timing test; the caller's bank/latch is assumed.
"""
import random
import sys
import zlib
from verify_sd_fastcrc_sum_avr import sections, sign


def run(words, kind, src_data, cart, raw, base, addr, delay, rng):
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    mem = bytearray(65536)
    flash = bytearray(65536)
    src, dst = (0x400, 0x800) if rng.randrange(2) else (0x800, 0x400)
    ptr = 0x300
    mem[src:src+512] = src_data
    mem[dst-1:dst+513] = bytes([0xa5])*514
    mem[ptr-1:ptr+3] = b'\xaa\x55\x55\xbb'
    for i in range(256):
        val = i
        for _ in range(8): val = (val>>1) ^ (0xedb88320 if val&1 else 0)
        flash[base+4*i:base+4*i+4] = val.to_bytes(4, 'little')
    def pair(n): return r[n] | r[n+1]<<8
    def setpair(n,v): r[n],r[n+1] = v&255,(v>>8)&255
    setpair(24,src);setpair(22,dst);setpair(20,addr if kind=='gb' else 0)
    setpair(16,raw);setpair(18,raw>>16);setpair(14,base);setpair(12,ptr)
    initial=r.copy()
    portf=0;portk=(addr>>8)&255;portl=(addr>>16)&255
    # Initial unrelated bits are randomized. All relevant controls high.
    ph=rng.randrange(256)|0x48;pj=rng.randrange(256)|2;pg=rng.randrange(256)|32
    initial_ports=(ph,pj,pg)
    pc=cycles=0;C=Z=False;stack=[];tx=bytearray();reads=0;ready=0
    last_addr=-100;low=-100;high=-100;controls=[]
    def control(label,old,new,bit):
        nonlocal low,high
        if (old^new)&bit:
            falling=not(new&bit)
            controls.append(label+('-' if falling else '+'))
            if label=='rd':
                if falling:
                    assert cycles-high>=4 if kind=='gb' else cycles-high>=1
                    if kind=='gb':assert cycles-last_addr>=4
                    low=cycles
                else: high=cycles
            if label=='g' and falling:low=cycles
    def read_cart(which):
        nonlocal reads
        assert not ph&0x40
        assert cycles-low >= (4 if kind=='gb' else 6 if kind=='md' else 5)
        assert len(tx)>0 and reads<512
        if kind=='gb':
            assert which=='c' and (portf|portk<<8)==addr+reads
        elif kind=='md':
            assert not(ph&8 or pj&2 or pg&32)
            assert (portf|portk<<8|portl<<16)==addr+reads//2
            assert which==('a' if reads%2==0 else 'c')
        else:assert which==('k' if reads%2==0 else 'f')
        value=cart[reads];reads+=1;return value
    while True:
        assert 0<=pc<len(words) and cycles<500000
        op=words[pc];pc+=1;cost=1
        d=(op>>4)&31;s=(op&15)|((op>>5)&16);top=op&0xfc00
        if op==0x9508:cycles+=4;break
        elif op==0:pass
        elif op&0xfe0f==0x920f:stack.append(r[d]);cost=2
        elif op&0xfe0f==0x900f:r[d]=stack.pop();cost=2
        elif op&0xff00==0x0100:setpair(2*((op>>4)&15),pair(2*(op&15)))
        elif op&0xf000==0xe000:r[16+((op>>4)&15)]=((op>>4)&0xf0)|(op&15)
        elif top in (0x0c00,0x1c00,0x2400,0x9c00):
            if top==0x2400:r[d]^=r[s];Z=r[d]==0
            elif top==0x9c00:
                v=r[d]*r[s];setpair(0,v);C=bool(v&0x8000);Z=v==0;cost=2
            else:
                v=r[d]+r[s]+(int(C) if top==0x1c00 else 0);r[d]=v&255;C=v>255;Z=r[d]==0
        elif op&0xfe0f in (0x9403,0x940a):r[d]=(r[d]+(1 if op&0xfe0f==0x9403 else -1))&255;Z=r[d]==0
        elif op&0xf000 in (0x4000,0x5000,0x6000,0x7000):
            d=16+((op>>4)&15);k=((op>>4)&0xf0)|(op&15)
            if op&0xf000==0x6000:r[d]|=k;Z=r[d]==0
            elif op&0xf000==0x7000:r[d]&=k;Z=r[d]==0
            else:
                v=r[d]-k-(int(C) if op&0xf000==0x4000 else 0);r[d]=v&255;C=v<0;Z=r[d]==0
        elif op&0xfc00 in (0xf000,0xf400):
            if {0:C,1:Z}[op&7]==(op&0xfc00==0xf000):pc+=sign((op>>3)&127,7);cost=2
        elif op&0xf000==0xc000:pc+=sign(op&0xfff,12);cost=2
        elif op&0xfe08==0xfe00:
            if r[d]&(1<<(op&7)):pc+=1;cost=2
        elif op&0xfe0f==0x900d:r[d]=mem[pair(26)];setpair(26,pair(26)+1);cost=2
        elif op&0xfe0f in (0x920c,0x920d,0x9209):
            reg=28 if op&0xfe0f==0x9209 else 26;mem[pair(reg)]=r[d]
            if op&0xfe0f!=0x920c:setpair(reg,pair(reg)+1)
            cost=2
        elif op&0xfe0f in (0x9004,0x9005):
            r[d]=flash[pair(30)]
            if op&0xfe0f==0x9005:setpair(30,pair(30)+1)
            cost=3
        elif op&0xf800 in (0xb000,0xb800):
            io=((op>>5)&0x30)|(op&15)
            if op&0xf800==0xb000:
                if io==0x2d:r[d]=0x80 if cycles>=ready else 0
                elif io==0x2e:assert cycles>=ready;r[d]=0xff
                elif io in (0,6,15):r[d]=read_cart({0:'a',6:'c',15:'f'}[io])
                else:raise AssertionError(hex(io))
            else:
                if io==0x2e:
                    assert cycles>=ready;tx.append(r[d]);ready=cycles+(delay or rng.randrange(16,80))
                elif io==0x11:portf=r[d];last_addr=cycles
                else:raise AssertionError(hex(io))
        elif op&0xfe0f==0x9000:
            a=words[pc];pc+=1;cost=2
            if a==0x106:r[d]=read_cart('k')
            else:r[d]={0x102:ph,0x105:pj}[a]
        elif op&0xfe0f==0x9200:
            a=words[pc];pc+=1;cost=2
            if a==0x108:portk=r[d];last_addr=cycles+1
            elif a==0x102:
                assert not ((ph^r[d])&~(0x48 if kind=='md' else 0x40))
                control('ce',ph,r[d],8);control('rd',ph,r[d],64);ph=r[d]
            elif a==0x105:
                assert kind=='md' and not((pj^r[d])&~2);control('j',pj,r[d],2);pj=r[d]
            else:raise AssertionError(hex(a))
        elif op&0xff00 in (0x9800,0x9a00):
            assert kind=='md' and (op&255)==0xa5;cost=2
            new=pg|32 if op&0xff00==0x9a00 else pg&~32;control('g',pg,new,32);pg=new
        else:raise AssertionError(hex(op))
        cycles+=cost
    assert not stack and r[1]==0 and all(r[i]==initial[i] for i in list(range(2,18))+[28,29])
    assert (ph,pj,pg)==initial_ports
    pattern=['ce-','rd-','j-','g-','ce+','rd+','j+','g+'] if kind=='md' else ['rd-','rd+']
    assert controls==pattern*(512 if kind=='gb' else 256)
    assert bytes(tx)==src_data and reads==512 and cycles>=ready
    assert mem[dst:dst+512]==cart and mem[dst-1]==mem[dst+512]==0xa5
    assert mem[src:src+512]==src_data and mem[ptr-1]==0xaa and mem[ptr+2]==0xbb
    assert (pair(22)|pair(24)<<16)==zlib.crc32(src_data,raw^0xffffffff)^0xffffffff
    expected=sum(src_data) if kind=='gb' else sum((src_data[i]<<8)|src_data[i+1] for i in range(0,512,2)) if kind=='md' else 0
    assert int.from_bytes(mem[ptr:ptr+2],'little')==expected&65535
    return cycles


def main():
    code=sections(sys.argv[1]);rng=random.Random(2801)
    for kind in ('gb','md','n64'):
        count=0;times=[]
        for base in (0x100,0x1234,0x70ff,0xfc00):
            for data in (bytes(512),bytes([255])*512,bytes(range(256))*2,rng.randbytes(512)):
                for raw in (0,0xffffffff,0x12345678,rng.randrange(1<<32)):
                    for delay in (16,32,64,128,0):
                        addr=rng.choice((0,0x200,0x3e00,0x7e00)) if kind=='gb' else rng.choice((0,0x7f00,0xff00,0x1fff00))
                        t=run(code[kind+'SdFastCrcSend512'],kind,data,rng.randbytes(512),raw,base,addr,delay,rng)
                        count+=1
                        if delay==16:times.append(t)
        print(kind,'PASS',count,'cases; cycles/512 at SPI=16:',min(times),max(times))

if __name__=='__main__':main()
