"""Check R22 images and count calls to the shared file constructor."""
from pathlib import Path
import json
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
check = runpy.run_path(str(HERE.parent/'pc136-size-21/offline/verify.py'))['check']
stats = runpy.run_path(str(HERE/'probe.py'))['stats']


def programmer_calls(symbols,listing):
    """Compare static call targets and the two delay loops, not bus timing."""
    calls={}
    for name in ('writeReproWordsR6_N64', 'writeReproBufferR8_GBA', 'writeReproR9_MD', 'programA29040DataR3_NES'):
        address,size = re.search(r'^(\w+) (\w+) [Tt] '+name+r'\(',symbols,re.M).groups()
        start=listing.index(address+' <'+name+'(')
        targets=[]
        loops=0
        for line in listing[start:start+50000].splitlines():
            instruction=re.match(r'^\s*([\da-f]+):\s',line)
            if instruction and int(instruction[1],16)>=int(address,16)+int(size,16):
                break
            if re.search(r'\bbrne\s+\.-4\b',line):
                loops+=1
            if re.search(r'\beicall\b',line):
                targets.append('eicall')
            call=re.search(r'\br?(?:call|jmp)\s+[^<]*<([^>(]+)',line)
            if call and not call[1].startswith(('.L','L0^','__prologue','__epilogue')):
                targets.append(call[1])
        if name=='programA29040DataR3_NES':
            assert loops==2 and targets.count('eicall')==2
        assert targets
        calls[name]=targets
    return calls


def compare(folder):
    result = {}
    for mode in ('before','both'):
        d=folder/mode
        symbols=(d/'avr-nm.txt').read_text()
        listing=(d/'avr-objdump.txt').read_text(errors='replace')
        calls=len(re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<HybridFsFile::HybridFsFile\(\)>',listing))
        ctor={int(x,16) for x in re.findall(r'^\w+ (\w+) [Tt] HybridFsFile::HybridFsFile\(\)$',symbols,re.M)}
        assert len(ctor)<=1 and (mode=='before' or (calls>1 and ctor)),(folder,calls,ctor)
        result[mode]=dict(constructorBytes=sum(ctor),callSites=calls,functions=stats(symbols,listing))
        if folder.name.endswith('-1'):
            targets=programmer_calls(symbols,listing)
            if mode=='before':
                expected=targets
            else:
                assert targets==expected,(folder,expected,targets)
    return result


if __name__=='__main__':
    root=Path(sys.argv[1])
    rows=json.loads((HERE/'measurements.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    report={}
    for i,r in enumerate(rows[:8]):
        folder=root/r['key']
        assert r==json.loads((root/f'shard-{i}.json').read_text())[0]
        check(folder,r)
        report[r['key']]=compare(folder)
    (root/'function-counts.json').write_text(json.dumps(report,indent=2)+'\n')
