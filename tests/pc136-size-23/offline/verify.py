"""Verify the eight primary R23 images, including exact bus code and loader data."""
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
           'pcPrintFlash','pcPrintlnFlash','readSegment_MSX','readBlocks_MSX',
           'selectMappingPage_SFM','resetMappingPair_SFM','sendReproCommandR4_SFM')
    for addr,size,name in re.findall(r'^(\w+) (\w+) [Tt] (\w+)\(',symbols,re.M):
        if name in names:
            assert name not in functions,name
            pos,n=int(addr,16),int(size,16)
            functions[name]=payload[pos:pos+n]
            assert n>0 and len(functions[name])==n
    return functions


def check(folder,row):
    checks['check'](folder,row)
    stats=checks['compare'](folder)
    a,b=examine(folder/'before'),examine(folder/'both')
    assert b['pcPrintFlash'] and b['pcPrintlnFlash']
    if row['key'].startswith('usual-'):
        for name in ('readData_MSX','readBankR94_SFM_SV','writeBank_SFM','controlOut_SFM','controlIn_SFM'):
            assert a[name]==b[name],(folder,name)
        assert a['readSegment_MSX'] and b['readBlocks_MSX']
        if row['key'].endswith('-1'):
            assert b['selectMappingPage_SFM'] and b['resetMappingPair_SFM']
    print('R23',folder.name,stats['both']['callSites'],{k:len(v) for k,v in b.items()})


if __name__=='__main__':
    root=Path(sys.argv[1])
    rows=json.loads((HERE/'measurements.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    for i,r in enumerate(rows[:8]):
        folder=root/r['key']
        assert r==json.loads((root/f'shard-{i}.json').read_text())[0]
        check(folder,r)
