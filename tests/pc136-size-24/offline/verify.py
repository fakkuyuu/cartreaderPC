"""Verify the eight primary R24 images, including exact bus code and loader data."""
from pathlib import Path
import json
import re
import runpy
import sys

HERE=Path(__file__).resolve().parents[1]
checks=runpy.run_path(str(HERE.parent/'pc136-size-22/offline/verify.py'))


def examine(folder):
    symbols=(folder/'avr-nm.txt').read_text()
    payload=(folder.parent/(folder.name+'-loader-check.bin')).read_bytes()
    functions={}
    names=('readData_MSX','readBankR94_SFM_SV','writeBank_SFM','controlOut_SFM','controlIn_SFM',
           'pcPrintFlash','pcPrintlnFlash','readBlocks_MSX','writeWord_MD','writeWord_CM',
           'writeWord_Acclaim_MD','readWord_MD','pulse_clock','writeEepromLines_MD',
           'setAcclaimLines_MD','waitEepromAck_MD','pcMenuInputReady','readPcMenuByte',
           'selectMappingPage_SFM','resetMappingPair_SFM','sendReproCommandR4_SFM')
    for addr,size,name in re.findall(r'^(\w+) (\w+) [Tt] (\w+)\(',symbols,re.M):
        if name in names:
            assert name not in functions,name
            pos,n=int(addr,16),int(size,16)
            functions[name]=payload[pos:pos+n]
            assert n>0 and len(functions[name])==n
    # The final JMP in readWord_MD targets a shared AVR register restore routine.
    # Decode the complete 22-bit word address before comparing both targets.
    read=functions['readWord_MD']
    op=int.from_bytes(read[-4:-2],'little')
    assert op & 0xfe0e == 0x940c
    dest=((op & 0x1f0)<<13 | (op & 1)<<16 | int.from_bytes(read[-2:],'little'))*2
    address,size=re.search(r'^(\w+) (\w+) T __epilogue_restores__$',symbols,re.M).groups()
    offset=dest-int(address,16)
    assert 0<=offset<int(size,16)
    functions['readWord_MD']=read[:-4]
    functions['epilogue']=offset.to_bytes(2,'little')+payload[dest:int(address,16)+int(size,16)]
    return functions


def check(folder,row):
    checks['check'](folder,row)
    stats=checks['compare'](folder)
    a,b=examine(folder/'before'),examine(folder/'both')
    for name in ('writeWord_MD','writeWord_CM','writeWord_Acclaim_MD','pulse_clock','readWord_MD','epilogue'):
        assert a[name]==b[name],(folder,name)
    assert b['writeEepromLines_MD'] and b['setAcclaimLines_MD'] and b['waitEepromAck_MD']
    listing=(folder/'both'/'avr-objdump.txt').read_text(errors='replace')
    cleanup=len(re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<HybridFsFile::~HybridFsFile\(\)>',listing))
    assert cleanup>1
    for helper,method in [('readPcMenuByte','read'),('pcMenuInputReady','available')]:
        start=listing.index('<'+helper+'()>:')
        at=int(listing[listing.rindex('\n',0,start)+1:start].strip(),16)
        calls=[]
        for line in listing[start:start+1200].splitlines():
            instruction=re.match(r'^\s*([\da-f]+):',line)
            if instruction and int(instruction[1],16)>=at+len(b[helper]):
                break
            target=re.search(r'\br?(?:call|jmp)\s+[^<]*<PcSerial::(\w+)\(',line)
            if target:
                calls.append(target[1])
        assert calls==[method],(folder,helper,calls)
    assert b['pcPrintFlash'] and b['pcPrintlnFlash']
    if row['key'].startswith('usual-'):
        for name in ('readData_MSX','readBankR94_SFM_SV','writeBank_SFM','controlOut_SFM','controlIn_SFM'):
            assert a[name]==b[name],(folder,name)
        assert a['readBlocks_MSX'] and b['readBlocks_MSX']
        if row['key'].endswith('-1'):
            assert b['selectMappingPage_SFM'] and b['resetMappingPair_SFM']
    print('R24',folder.name,stats['both']['callSites'],cleanup,len(b['readPcMenuByte']),len(b['pcMenuInputReady']))


if __name__=='__main__':
    root=Path(sys.argv[1])
    rows=json.loads((HERE/'measurements.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    for i,r in enumerate(rows[:8]):
        folder=root/r['key']
        assert r==json.loads((root/f'shard-{i}.json').read_text())[0]
        check(folder,r)
