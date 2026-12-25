"""Validate the primary R25 ELF, HEX, storage and N64 bus implementations."""
from pathlib import Path
import json
import re
import runpy
import sys

HERE=Path(__file__).resolve().parents[1]
previous=runpy.run_path(str(HERE.parent/'pc136-size-24/offline/verify.py'))
avr=runpy.run_path(str(HERE.parents[1]/'.github/scripts/pc136-linked.py'))


def bus(path):
    nm=(path/'avr-nm.txt').read_text()
    raw=(path.parent/(path.name+'-loader-check.bin')).read_bytes()
    table={symbol:(int(addr,16),int(size,16)) for addr,size,symbol in
           re.findall(r'^(\w+) (\w+) [Tt] (.+)$',nm,re.M)}
    def block(name):
        (pos,n),=[v for k,v in table.items() if k.split('(')[0]==name and '::' not in k]
        assert n and pos+n<=len(raw)
        return pos,raw[pos:pos+n]
    data={}
    for name in ['readWord_N64','writeWord_N64','setAddress_N64','readN64WordsToBuffer']:
        pos,code=block(name)
        if name in ('readWord_N64','writeWord_N64'):
            data[name]=code
            continue
        # GCC shares the register save/restore routine. Check Z is precisely
        # the address after its JMP, and compare both entry offsets and bodies.
        low=avr['ldi_value'](code[4:6],30)
        high=avr['ldi_value'](code[6:8],31)
        assert 2*(low+(high<<8))==pos+12
        for offset,symbol in [(8,'__prologue_saves__'),(len(code)-4,'__epilogue_restores__')]:
            target=avr['absolute_jump'](code[offset:offset+4])
            base,size=table[symbol]
            assert base<=target<base+size
            data[name+symbol]=(target-base,raw[target:base+size])
        data[name]=code[:4]+code[12:-4]
    return data


def check(folder,row):
    previous['check'](folder,row)
    before,after=[bus(folder/m) for m in ('before','both')]
    assert before==after,(folder,[k for k in before if before[k]!=after[k]])
    nm=(folder/'both/avr-nm.txt').read_text()
    listing=(folder/'both/avr-objdump.txt').read_text(errors='replace')
    targets={
        'readCurrentFileByte':'HybridFsFile::read()',
        'readIntoSdBuffer':'HybridFsFile::read(void*, unsigned int)',
        'writeFromSdBuffer':'HybridFsFile::write(unsigned char const*, unsigned int)',
        'currentFileLength':'HybridFsFile::fileSize() const',
        'shortDelayMs':'delay',
    }
    counts={}
    for name,target in targets.items():
        addr,size=re.search(r'^(\w+) (\w+) [Tt] '+name+r'\(',nm,re.M).groups()
        start=listing.index(addr+' <'+name+'(')
        calls=[]
        for line in listing[start:start+2000].splitlines():
            ins=re.match(r'^\s*([\da-f]+):',line)
            if ins and int(ins[1],16)>=int(addr,16)+int(size,16):
                break
            call=re.search(r'\br?(?:call|jmp)\s+[^<]*<(.+)>',line)
            if call:
                calls.append(call[1])
        assert calls==[target],(folder,name,calls)
        count=len(re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<'+name+r'\(',listing))
        assert count>=2,(folder,name,count)
        counts[name]=count
    print('R25',folder.name,counts)


if __name__=='__main__':
    root=Path(sys.argv[1])
    rows=json.loads((HERE/'measurements.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    for i,r in enumerate(rows[:8]):
        folder=root/r['key']
        assert r==json.loads((root/f'shard-{i}.json').read_text())[0]
        check(folder,r)
