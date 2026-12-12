#!/usr/bin/env python3
"""Execute the actual assembled AVR sections, checking ABI, data, SPI and bus timing.
Usage: python verify_sd_fastcrc_sum_avr.py <avr-elf-object>
The model covers the instructions used by these two kernels, not the whole MCU.
"""
import struct
import random
import sys
import zlib


def sections(path):
    data = open(path, 'rb').read()
    assert data[:6] == b'\x7fELF\x01\x01'
    assert struct.unpack_from('<H', data, 18)[0] == 83  # EM_AVR
    off = struct.unpack_from('<I', data, 32)[0]
    ent, count, names = struct.unpack_from('<HHH', data, 46)
    sh = [struct.unpack_from('<10I', data, off+i*ent) for i in range(count)]
    n = sh[names]
    strings = data[n[4]:n[4]+n[5]]
    result = {}
    for h in sh:
        name = strings[h[0]:].split(b'\0',1)[0].decode()
        if name.startswith('.text.'):
            result[name[6:]] = struct.unpack('<'+'H'*(h[5]//2), data[h[4]:h[4]+h[5]])
        assert not name.startswith('.rel.text.') and not name.startswith('.rela.text.'), 'unresolved branch relocation'
    return result


def sign(v, bits):
    return v - (1 << bits) if v & (1 << (bits-1)) else v


def run(words, source, cart, raw, table_base, addr, delay, fused, rng):
    r = [rng.randrange(256) for _ in range(32)]
    r[1] = 0
    mem = bytearray(65536)
    src, dst = (0x400, 0x800) if rng.randrange(2) else (0x800, 0x400)
    ptr = 0x300
    mem[src:src+512] = source
    mem[dst:dst+512] = bytes([0xa5])*512
    mem[ptr-1:ptr+3] = b'\xaa\x55\x55\xbb'
    flash = bytearray(65536)
    for i in range(256):
        val = i
        for _ in range(8): val = (val >> 1) ^ (0xedb88320 if val & 1 else 0)
        struct.pack_into('<I', flash, table_base+4*i, val)
    def pair(n): return r[n] | r[n+1]<<8
    def setpair(n,v): r[n],r[n+1] = v&255,(v>>8)&255
    def setraw(n,v): setpair(n,v);setpair(n+2,v>>16)
    setpair(24,src)
    if fused:
        setpair(22,dst);setpair(20,addr);setraw(16,raw);setpair(14,table_base);setpair(12,ptr)
    else:
        setraw(20,raw);setpair(18,table_base);setpair(16,ptr)
    initial = r.copy()
    saved = list(range(2,18))+[28,29]
    pc = cycles = 0
    C = Z = False
    stack = []
    tx = bytearray(); read_addrs=[]
    portf=portk=0; last_addr=-100; ready=0
    while True:
        assert 0 <= pc < len(words)
        assert cycles < 500000
        op=words[pc];pc+=1; cost=1
        d=(op>>4)&31; s=(op&15)|((op>>5)&16)
        top=op&0xfc00
        if op==0x9508: cycles+=4;break
        elif op&0xfe0f==0x920f: stack.append(r[d]);cost=2
        elif op&0xfe0f==0x900f: r[d]=stack.pop();cost=2
        elif op&0xff00==0x0100: setpair(2*((op>>4)&15),pair(2*(op&15)))
        elif op&0xf000==0xe000: r[16+((op>>4)&15)]=((op>>4)&0xf0)|(op&15)
        elif top in (0x0c00,0x1c00,0x2400,0x9c00):
            if top==0x2400: r[d]^=r[s]; Z=r[d]==0
            elif top==0x9c00:
                v=r[d]*r[s];setpair(0,v);C=bool(v&0x8000);Z=v==0;cost=2
            else:
                v=r[d]+r[s]+(int(C) if top==0x1c00 else 0);r[d]=v&255;C=v>255;Z=r[d]==0
        elif op&0xfe0f in (0x9403,0x940a):
            r[d]=(r[d]+(1 if op&0xfe0f==0x9403 else -1))&255;Z=r[d]==0
        elif op&0xf000 in (0x4000,0x5000):
            d=16+((op>>4)&15); k=((op>>4)&0xf0)|(op&15)
            v=r[d]-k-(int(C) if op&0xf000==0x4000 else 0)
            r[d]=v&255;C=v<0;Z=(Z and r[d]==0) if op&0xf000==0x4000 else r[d]==0
        elif op&0xfc00 in (0xf000,0xf400):
            flag={0:C,1:Z}[op&7]
            if flag==(op&0xfc00==0xf000): pc+=sign((op>>3)&127,7);cost=2
        elif op&0xf000==0xc000: pc+=sign(op&0xfff,12);cost=2
        elif op&0xfe08==0xfe00:
            if r[d]&(1<<(op&7)): pc+=1;cost=2
        elif op&0xfe0f==0x900d: r[d]=mem[pair(26)];setpair(26,pair(26)+1);cost=2
        elif op&0xfe0f in (0x920c,0x920d,0x9209):
            reg=28 if op&0xfe0f==0x9209 else 26
            mem[pair(reg)]=r[d]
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
                elif io==6:
                    a=portf|(portk<<8)
                    assert cycles-last_addr>=6 and a==addr+len(read_addrs)
                    assert len(read_addrs)<512
                    read_addrs.append(a);r[d]=cart[len(read_addrs)-1]
                else: raise AssertionError(hex(io))
            else:
                if io==0x2e:
                    assert cycles>=ready,'SPI overwrite'
                    tx.append(r[d]);ready=cycles+(delay if delay else rng.randrange(16,80))
                elif io==0x11:portf=r[d];last_addr=cycles
                else:raise AssertionError(hex(io))
        elif op&0xfe0f==0x9200:
            a=words[pc];pc+=1;assert a==0x108
            portk=r[d];last_addr=cycles+1;cost=2
        else:raise AssertionError(hex(op))
        cycles+=cost
    assert not stack and r[1]==0 and all(r[i]==initial[i] for i in saved)
    expected=zlib.crc32(source,raw^0xffffffff)^0xffffffff
    actual=pair(22)|(pair(24)<<16)
    assert actual==expected,(hex(actual),hex(expected))
    assert int.from_bytes(mem[ptr:ptr+2],'little')==sum(source)%65536
    assert mem[ptr-1]==0xaa and mem[ptr+2]==0xbb and mem[src:src+512]==source
    if fused:
        assert tx==source and mem[dst:dst+512]==cart and len(read_addrs)==512 and cycles>=ready
    else:assert not tx and not read_addrs and mem[dst:dst+512]==bytes([0xa5])*512
    return cycles


def main():
    code=sections(sys.argv[1]);rng=random.Random(2601)
    plain=fused=0;times={}
    for base in (0x100,0x1234,0x70ff,0xfc00):
        for pattern in (bytes(512),bytes([255])*512,bytes(range(256))*2,bytes(rng.randrange(256) for _ in range(512))):
            for raw in (0,0xffffffff,0x12345678,rng.randrange(1<<32)):
                cart=bytes(rng.randrange(256) for _ in range(512))
                t=run(code['sdFastCrcSumFlash512'],pattern,cart,raw,base,0,16,False,rng);plain+=1
                times['plain']=t
                for delay in (16,17,32,64,128,256,0):
                    addr=rng.choice((0x200,0x7e00,0x8000,0xfe00))
                    t=run(code['snesSdFastCrcSend512'],pattern,cart,raw,base,addr,delay,True,rng);fused+=1
                    times[str(delay)]=t
    print('PASS:',plain,'plain +',fused,'fused binary cases; cycles/512:',times)

if __name__=='__main__':main()
