#!/usr/bin/env python3
"""Execute assembled AVR kernels with simulated SPI and cartridge GPIO.
Usage: python pc/verify_pce_ws_sd_avr.py PceWsSdFastAvr.o
This checks digital instruction timing, not electrical timing or SD throughput.
"""
import random
import struct
import sys
import zlib


def sections(path):
    data = open(path, 'rb').read()
    assert data[:6] == b'\x7fELF\x01\x01'
    h = struct.unpack_from('<16sHHIIIIIHHHHHH', data)
    sh = [struct.unpack_from('<10I', data, h[6]+i*h[11]) for i in range(h[12])]
    names = data[sh[h[13]][4]:sh[h[13]][4]+sh[h[13]][5]]
    result = {}
    for s in sh:
        name = names[s[0]:].split(b'\0', 1)[0].decode()
        if name.startswith('.text.'):
            result[name[6:]] = list(struct.unpack_from('<'+'H'*(s[5]//2), data, s[4]))
    return result


def sign(v, bits):
    return v-(1<<bits) if v & (1<<(bits-1)) else v


TABLE = b''.join((zlib.crc32(bytes([i]), 0xffffffff)^0xffffffff).to_bytes(4, 'little') for i in range(256))
REVERSE = bytes(int(f'{i:08b}'[::-1], 2) for i in range(256))


def run(words, ws, swap, ram, source, cart, seed, base, addr, delay, rng, jitter=True):
    r = [rng.randrange(256) for _ in range(32)]; r[1] = 0
    mem = bytearray(65536); flash = bytearray(65536)
    src, dst = (0x400, 0x800) if rng.randrange(2) else (0x800, 0x400)
    ptr = 0x300 if ws else 0x715d
    mem[src:src+512] = source; mem[dst-1:dst+513] = b'\xa5'*514
    mem[0x2ff:0x303] = b'\xaa\x55\x55\xbb'
    (mem if ram else flash)[base:base+1024] = TABLE
    if not ws: flash[ptr:ptr+256] = REVERSE
    def pair(n): return r[n] | r[n+1]<<8
    def setpair(n, v): r[n],r[n+1] = v&255,(v>>8)&255
    setpair(24, src); setpair(22, dst); setpair(20, addr)
    setpair(16, seed); setpair(18, seed>>16); setpair(14, base); setpair(12, ptr)
    initial = r.copy()
    portf = 0; portk = addr>>8; ph = rng.randrange(256)|0x48; init_ph = ph
    pc = cycles = 0; C = Z = False; stack = []; tx = bytearray(); reads = 0
    ready = 0; acked = drained = False; last_tx = -100; last_addr = low = -100
    min_wire = min_access = 100000; strobes = 0
    def read_cart(io):
        nonlocal reads, min_access
        assert reads < 512 and tx
        if ws:
            assert not ph&0x48 and io == (0 if reads%2==0 else 6)
            assert (portf|portk<<8) == addr+(reads&~1)
            elapsed = cycles-low; assert elapsed >= 3
            v = cart[reads^1]
        else:
            assert io == 6 and (portf|portk<<8) == addr+reads
            elapsed = cycles-last_addr; assert elapsed >= 16
            v = REVERSE[cart[reads]] if swap else cart[reads]
        min_access = min(min_access, elapsed); reads += 1; return v
    while True:
        assert 0 <= pc < len(words) and cycles < 500000
        op = words[pc]; pc += 1; cost = 1
        d = (op>>4)&31; s = (op&15)|((op>>5)&16); top = op&0xfc00
        if op == 0x9508: cycles += 4; break
        elif op&0xfe0f == 0x920f: stack.append(r[d]); cost = 2
        elif op&0xfe0f == 0x900f: r[d] = stack.pop(); cost = 2
        elif op&0xff00 == 0x0100: setpair(2*((op>>4)&15), pair(2*(op&15)))
        elif top == 0x2c00: r[d] = r[s]
        elif op&0xf000 == 0xe000: r[16+((op>>4)&15)] = ((op>>4)&0xf0)|(op&15)
        elif top in (0x0c00, 0x1c00, 0x2400, 0x9c00):
            if top == 0x2400: r[d] ^= r[s]; Z = r[d]==0
            elif top == 0x9c00:
                v = r[d]*r[s]; setpair(0,v); C = bool(v&0x8000); Z = v==0; cost = 2
            else:
                v = r[d]+r[s]+(int(C) if top==0x1c00 else 0)
                r[d] = v&255; C = v>255; Z = r[d]==0
        elif op&0xfe0f in (0x9403,0x940a):
            r[d] = (r[d]+(1 if op&0xfe0f==0x9403 else -1))&255; Z = r[d]==0
        elif op&0xf000 == 0x5000:  # SUBI: low-byte increment by two
            d = 16+((op>>4)&15); k = ((op>>4)&0xf0)|(op&15)
            v = r[d]-k; r[d] = v&255; C = v<0; Z = r[d]==0
        elif op&0xf000 in (0x6000,0x7000):
            d = 16+((op>>4)&15); k = ((op>>4)&0xf0)|(op&15)
            r[d] = r[d]|k if op&0xf000==0x6000 else r[d]&k; Z = r[d]==0
        elif op&0xfc00 in (0xf000,0xf400):
            if {0:C,1:Z}[op&7] == (op&0xfc00==0xf000): pc += sign((op>>3)&127,7); cost = 2
        elif op&0xf000 == 0xc000: pc += sign(op&0xfff,12); cost = 2
        elif op&0xfe08 == 0xfe00:
            if r[d]&(1<<(op&7)): pc += 1; cost = 2
        elif op&0xfe0f == 0x900d: r[d] = mem[pair(26)]; setpair(26,pair(26)+1); cost = 2
        elif op&0xfe0f in (0x920c,0x920d,0x9209):
            reg = 28 if op&0xfe0f==0x9209 else 26; mem[pair(reg)] = r[d]
            if op&0xfe0f!=0x920c: setpair(reg,pair(reg)+1)
            cost = 2
        elif op&0xfe0f in (0x8000,0x9001):
            assert ram and base <= pair(30) < base+1024
            r[d] = mem[pair(30)]; cost = 2
            if op&0xfe0f==0x9001: setpair(30,pair(30)+1)
        elif op&0xfe0f in (0x9004,0x9005):
            assert (not ram and base<=pair(30)<base+1024) or (swap and ptr<=pair(30)<ptr+256)
            r[d] = flash[pair(30)]; cost = 3
            if op&0xfe0f==0x9005: setpair(30,pair(30)+1)
        elif op&0xf800 in (0xb000,0xb800):
            io = ((op>>5)&0x30)|(op&15)
            if op&0xf800==0xb000:
                if io==0x2d:
                    r[d] = 0x80 if cycles>=ready else 0
                    if tx and cycles>=ready: acked = True
                elif io==0x2e:
                    assert cycles>=ready and acked; drained = True; acked = False; r[d] = 0xff
                elif io in (0,6): r[d] = read_cart(io)
                else: raise AssertionError(hex(io))
            else:
                if io==0x2e:
                    assert cycles>=ready and (not tx or acked)
                    if tx: min_wire = min(min_wire, cycles-last_tx)
                    tx.append(r[d]); last_tx = cycles; ready = cycles+delay; acked = drained = False
                elif io==0x11: portf = r[d]; last_addr = cycles
                else: raise AssertionError(hex(io))
        elif op&0xfe0f==0x9000:
            a = words[pc]; pc += 1; cost = 2; assert ws and a==0x102; r[d] = ph
        elif op&0xfe0f==0x9200:
            a = words[pc]; pc += 1; cost = 2
            if a==0x108: portk = r[d]; last_addr = cycles+1
            elif a==0x102:
                assert ws and not((ph^r[d])&~0x48) and (ph^r[d])==0x48
                ph = r[d]; strobes += 1
                if not ph&0x48: low = cycles+1
            else: raise AssertionError(hex(a))
        else: raise AssertionError(hex(op))
        cycles += cost
        if jitter and rng.randrange(128)==0: cycles += rng.randrange(1,50)
    assert not stack and r[1]==0 and all(r[i]==initial[i] for i in list(range(2,18))+[28,29])
    assert ph==init_ph and strobes==(512 if ws else 0)
    assert bytes(tx)==source and reads==512 and drained
    assert mem[dst:dst+512]==cart and mem[dst-1]==mem[dst+512]==0xa5
    assert mem[src:src+512]==source and mem[0x2ff]==0xaa and mem[0x302]==0xbb
    assert (pair(22)|pair(24)<<16)==zlib.crc32(source,seed^0xffffffff)^0xffffffff
    if ws: assert int.from_bytes(mem[ptr:ptr+2],'little')==sum(source)&65535
    else: assert mem[0x300:0x302]==b'\x55\x55' and flash[ptr:ptr+256]==REVERSE
    if ram: assert mem[base:base+1024]==TABLE
    return cycles, min_wire, min_access


def main():
    code = sections(sys.argv[1]); rng = random.Random(4301)
    baseline = sections(sys.argv[2]) if len(sys.argv)>2 else None
    for machine, ws, swap in [('pceRaw',False,False),('pceSwap',False,True),('ws',True,False)]:
        for ram in (False,True):
            name = machine+('SdFastCrcRamSend512' if ram else 'SdFastCrcSend512')
            if ram and name not in code: continue
            results = []
            for base in ((0x1200,0x1341,0x17ff) if ram else (0x100,0x1200,0xfc00)):
                for source in (bytes(512),bytes([255])*512,bytes(range(256))*2,rng.randbytes(512)):
                    for raw in (0,0xffffffff,rng.randrange(1<<32)):
                        for delay in (16,18,20):
                            addr = rng.choice((0,0x200,0x7e00,0xfe00))
                            results.append(run(code[name],ws,swap,ram,source,rng.randbytes(512),raw,base,addr,delay,rng))
            print(name, 'PASS', len(results), 'cases; max cycles', max(x[0] for x in results),
                  'min SPI cycles', min(x[1] for x in results), 'min access cycles', min(x[2] for x in results), flush=True)
            # Compare identical inputs without simulated IRQ stalls. This
            # reports CPU cycles, not card busy time or real ROM throughput.
            args = (ws,swap,ram,bytes(range(256))*2,bytes(range(256))*2,
                    0xffffffff,0x1341 if ram else 0x1200,0xfe00,20)
            after = run(code[name],*args,random.Random(46),jitter=False)
            if baseline is not None:
                before = run(baseline[name],*args,random.Random(46),jitter=False)
                print(name, 'no-jitter cycles',before[0], '->',after[0],
                      'saved',before[0]-after[0], flush=True)
                assert after[0] < before[0]

if __name__=='__main__': main()
