#!/usr/bin/env python3
"""Execute actual AVR object instructions; not a physical timing test.
Usage: python pc/verify_sd_fastcrc_tight_avr.py tight.o
Requires the 8 MHz SPI, aligned table and caller bus-ownership contracts.
"""
import random
import struct
import sys
import zlib


def sections(path):
    data = open(path, 'rb').read()
    assert data[:6] == b'\x7fELF\x01\x01'
    hdr = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    off, size, num, names = hdr[6], hdr[11], hdr[12], hdr[13]
    sh = [struct.unpack_from('<10I', data, off+i*size) for i in range(num)]
    st = data[sh[names][4]:sh[names][4]+sh[names][5]]
    names = [st[s[0]:].split(b'\0', 1)[0].decode() for s in sh]
    result = {}
    for i, s in enumerate(sh):
        name = names[i]
        if name.startswith('.text.'):
            result[name[6:]] = list(struct.unpack_from('<'+'H'*(s[5]//2), data, s[4]))
    # Phase 37: resolve the absolute JMP relocation to the shared epilogue
    # in a private per-kernel instruction image. The original instruction
    # remains JMP (3 cycles); only the linked word address is synthesized.
    tails = {'.text.sdTightGbaReturn', '.text.sdTightPairReturn'}
    for rel in sh:
        if rel[1] != 4:  # SHT_RELA
            continue
        target = names[rel[7]]
        if not target.startswith('.text.') or not target.endswith('Send512'):
            continue
        syms = sh[rel[6]]
        for pos in range(rel[4], rel[4]+rel[5], rel[9] or 12):
            offset, info, addend = struct.unpack_from('<IIi', data, pos)
            if (info & 255) != 18:  # R_AVR_CALL, also used by JMP
                continue
            _, value, _, _, _, ndx = struct.unpack_from('<IIIBBH', data,
                syms[4] + (info >> 8) * syms[9])
            assert ndx < len(names) and names[ndx] in tails
            assert value + addend == 0 and offset % 2 == 0
            words = result[target[6:]]
            at = offset // 2
            assert words[at] == 0x940c and at+2 == len(words)
            words[at+1] = len(words)
            words.extend(result[names[ndx][6:]])
    return result


def sign(v, bits):
    return v-(1<<bits) if v & (1<<(bits-1)) else v


TABLE = b''.join((zlib.crc32(bytes([i]), 0xffffffff)^0xffffffff).to_bytes(4, 'little') for i in range(256))


def run(words, kind, source, cart, seed, base, addr, delay, rng, jitter=False):
    r = [rng.randrange(256) for _ in range(32)]; r[1] = 0
    mem = bytearray(65536); flash = bytearray(65536)
    src, dst = (0x400,0x800) if rng.randrange(2) else (0x800,0x400)
    ptr = 0x300
    ram = kind.endswith('ram')
    if ram: kind = kind[:-3]
    mem[src:src+512] = source; mem[dst-1:dst+513] = b'\xa5'*514
    mem[ptr-1:ptr+3] = b'\xaa\x55\x55\xbb'; flash[base:base+1024] = TABLE
    if ram:
        assert not (base < max(src,dst)+512 and base+1024 > min(src,dst))
        mem[base:base+1024] = TABLE
    def pair(n): return r[n] | r[n+1]<<8
    def setpair(n,v): r[n],r[n+1] = v&255,(v>>8)&255
    setpair(24,src);setpair(22,dst)
    if kind == 'gba':
        setpair(18,seed);setpair(20,seed>>16);setpair(16,base)
    else:
        setpair(20,addr);setpair(16,seed);setpair(18,seed>>16)
        setpair(14,base);setpair(12,ptr)
    initial=r.copy()
    portf=0;portk=(addr>>8)&255;portl=(addr>>16)&255
    ph=rng.randrange(256)|0x48;pj=rng.randrange(256)|2;pg=rng.randrange(256)|32
    init_ports=(ph,pj,pg)
    pc=cycles=0;C=Z=False;stack=[];tx=bytearray();reads=0
    ready=0;last_tx=-100;acked=False;drained=False;min_status=100000;min_wire=100000
    last_addr=low=high=-100;controls=[];last_read=-100
    def control(label,old,new,bit):
        nonlocal low,high
        if (old^new)&bit:
            falling=not(new&bit);controls.append(label+('-' if falling else '+'))
            if label=='rd':
                if falling:
                    assert cycles-high>=4,(kind,cycles-high)
                    if kind=='gb':assert cycles-last_addr>=4
                    low=cycles
                else:high=cycles
            if kind=='md' and label=='g' and falling:low=cycles
    def read_cart(which):
        nonlocal reads,last_read
        assert reads<512 and tx
        if kind=='snes':
            assert which=='c' and (portf|portk<<8)==addr+reads
            assert cycles-last_addr>=6
        else:
            assert not ph&0x40
            assert cycles-low >= (6 if kind=='md' else 5 if kind=='n64' else 4)
            if kind=='gb':assert which=='c' and (portf|portk<<8)==addr+reads
            elif kind=='md':
                assert not(ph&8 or pj&2 or pg&32)
                assert (portf|portk<<8|portl<<16)==addr+reads//2
                assert which==('a' if reads%2==0 else 'c')
            else:assert which==('k' if reads%2==0 else 'f')
        value=cart[reads^1 if kind=='gba' else reads]
        reads+=1;last_read=cycles;return value
    while True:
        assert 0<=pc<len(words) and cycles<500000,(kind,pc,cycles)
        op=words[pc];pc+=1;cost=1
        d=(op>>4)&31;s=(op&15)|((op>>5)&16);top=op&0xfc00
        if op==0x9508:cycles+=4;break
        elif op==0:pass
        elif op&0xfe0f==0x920f:stack.append(r[d]);cost=2
        elif op&0xfe0f==0x900f:r[d]=stack.pop();cost=2
        elif op&0xff00==0x0100:setpair(2*((op>>4)&15),pair(2*(op&15)))
        elif top==0x2c00:r[d]=r[s]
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
        elif op==0x940c:
            target=words[pc]
            assert pc<target<len(words)
            pc=target;cost=3
        elif op&0xf000==0xc000:pc+=sign(op&0xfff,12);cost=2
        elif op&0xfe08==0xfe00:
            if r[d]&(1<<(op&7)):pc+=1;cost=2
        elif op&0xfe0f==0x900d:r[d]=mem[pair(26)];setpair(26,pair(26)+1);cost=2
        elif op&0xfe0f in (0x920c,0x920d,0x9209):
            reg=28 if op&0xfe0f==0x9209 else 26;mem[pair(reg)]=r[d]
            if op&0xfe0f!=0x920c:setpair(reg,pair(reg)+1)
            cost=2
        elif op&0xfe0f in (0x8000,0x9001):
            assert ram and base<=pair(30)<base+1024
            r[d]=mem[pair(30)]
            if op&0xfe0f==0x9001:setpair(30,pair(30)+1)
            cost=2
        elif op&0xfe0f in (0x9004,0x9005):
            assert base<=pair(30)<base+1024
            r[d]=flash[pair(30)]
            if op&0xfe0f==0x9005:setpair(30,pair(30)+1)
            cost=3
        elif op&0xf800 in (0xb000,0xb800):
            io=((op>>5)&0x30)|(op&15)
            if op&0xf800==0xb000:
                if io==0x2d:
                    r[d]=0x80 if cycles>=ready else 0
                    if tx and cycles>=ready:acked=True;min_status=min(min_status,cycles-last_tx)
                elif io==0x2e:
                    assert cycles>=ready and acked;drained=True;acked=False;r[d]=0xff
                elif io==0x14:
                    assert kind=='md'
                    r[d]=pg
                elif io in (0,6,15):r[d]=read_cart({0:'a',6:'c',15:'f'}[io])
                else:raise AssertionError(hex(io))
            else:
                if io==0x2e:
                    assert cycles>=ready and (not tx or acked),(kind,len(tx),cycles-ready)
                    if tx:min_wire=min(min_wire,cycles-last_tx)
                    tx.append(r[d]);last_tx=cycles;ready=cycles+delay;acked=False;drained=False
                elif io==0x11:portf=r[d];last_addr=cycles
                elif io==0x14:
                    assert kind=='md' and not((pg^r[d])&~32)
                    control('g',pg,r[d],32);pg=r[d]
                else:raise AssertionError(hex(io))
        elif op&0xfe0f==0x9000:
            a=words[pc];pc+=1;cost=2
            if a==0x106:r[d]=read_cart('k')
            else:r[d]={0x102:ph,0x105:pj}[a]
        elif op&0xfe0f==0x9200:
            a=words[pc];pc+=1;cost=2
            if a==0x108:portk=r[d];last_addr=cycles+1
            elif a==0x102:
                assert not((ph^r[d])&~(0x48 if kind=='md' else 0x40))
                control('ce',ph,r[d],8);control('rd',ph,r[d],64);ph=r[d]
            elif a==0x105:
                assert kind=='md' and not((pj^r[d])&~2);control('j',pj,r[d],2);pj=r[d]
            else:raise AssertionError(hex(a))
        elif op&0xff00 in (0x9800,0x9a00):
            assert kind=='md' and (op&255)==0xa5;cost=2
            new=pg|32 if op&0xff00==0x9a00 else pg&~32;control('g',pg,new,32);pg=new
        else:raise AssertionError(hex(op))
        cycles+=cost
        if jitter and rng.randrange(128)==0:cycles+=rng.randrange(1,60)
    assert not stack and r[1]==0 and all(r[i]==initial[i] for i in list(range(2,18))+[28,29])
    assert (ph,pj,pg)==init_ports
    pattern=['ce-','rd-','j-','g-','ce+','rd+','j+','g+'] if kind=='md' else ['rd-','rd+']
    assert controls==([] if kind=='snes' else pattern*(512 if kind=='gb' else 256))
    assert bytes(tx)==source and reads==512 and drained
    if ram: assert mem[base:base+1024]==TABLE
    assert mem[dst:dst+512]==cart and mem[dst-1]==mem[dst+512]==0xa5
    assert mem[src:src+512]==source and mem[ptr-1]==0xaa and mem[ptr+2]==0xbb
    assert (pair(22)|pair(24)<<16)==zlib.crc32(source,seed^0xffffffff)^0xffffffff
    if kind!='gba':
        expected=sum(source) if kind in ('gb','snes') else sum((source[i]<<8)|source[i+1] for i in range(0,512,2)) if kind=='md' else 0
        assert int.from_bytes(mem[ptr:ptr+2],'little')==expected&65535
    return cycles,min_status,min_wire


def main():
    code=sections(sys.argv[1]);rng=random.Random(2901)
    for kind in ('gba','snes','gb','md','n64','gbaram','snesram','gbram','mdram','n64ram'):
        ram = kind.endswith('ram')
        machine = kind[:-3] if ram else kind
        symbol=machine+('SdFastCrcRamSend512' if ram else 'SdFastCrcSend512')
        if symbol not in code and ram: continue
        count=0;stats=[]
        for base in ((0x1200,0x1341,0x17ff) if ram else (0x100,0x1200,0xfc00)):
            for data in (bytes(512),bytes([255])*512,bytes(range(256))*2,rng.randbytes(512)):
                for raw in (0,0xffffffff,0x12345678,rng.randrange(1<<32)):
                    for delay in (16,17,18):
                        addr=rng.choice((0,0x200,0x7e00,0xfe00)) if machine in ('gb','snes') else rng.choice((0,0x7f00,0xff00))
                        if machine=='gb':addr&=0x7fff
                        result=run(code[symbol],kind,data,rng.randbytes(512),raw,base,addr,delay,rng,delay==18)
                        count+=1
                        if delay!=18:stats.append(result)
        print(kind,'PASS',count,'cases; cycles',min(x[0] for x in stats),max(x[0] for x in stats),'min status',min(x[1] for x in stats),'min wire',min(x[2] for x in stats),flush=True)

if __name__=='__main__':main()
