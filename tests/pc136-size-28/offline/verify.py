"""Check the R28 summary and unpacked primary build evidence against R27."""
from pathlib import Path
import json
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent/'pc136-size-27'
R27 = runpy.run_path(str(OLD/'offline/verify.py'))


def check_calls(folder):
    R27['helpers'](folder)
    nm = (folder/'both/avr-nm.txt').read_text()
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    sites = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<([^(\n]+)\(',listing)
    expected = {
        'availableInCurrentFile':'HybridFsFile::available',
        'skipCurrentDbLine':'skip_line',
        'readCurrentDbLine':'get_line',
        'formatByteHex':'formatFixedHex',
        'formatWordHex':'formatFixedHex',
        'currentFilePosition':'HybridFsFile::curPosition',
    }
    if folder.name.startswith('usual-'):
        expected['writeReportLine'] = 'Print::println'
        expected['seekCurrentRelative'] = 'HybridFsFile::seekCur'
    if folder.name.endswith('-1'):
        expected['matchesReproId_N64'] = 'strcmp'
    counts = {}
    for name,target in expected.items():
        (addr,size), = re.findall(r'^(\w+) (\w+) [Tt] '+name+r'\(',nm,re.M)
        counts[name] = sites.count(name)
        assert counts[name] >= 2, (folder,name,counts)
        start = listing.index(addr+' <'+name+'(')
        calls = []
        for line in listing[start:start+2500].splitlines():
            pc = re.match(r'^\s*([0-9a-f]+):',line)
            if pc and int(pc[1],16)>=int(addr,16)+int(size,16):
                break
            dest = re.search(r'\br?(?:call|jmp)\s+[^<]*<([^>(]+)',line)
            if dest and not dest[1].startswith(('.L','L0^','__epilogue','__prologue')):
                calls.append(dest[1])
        assert calls==[target], (folder,name,calls)
    if folder.name.endswith('-1'):
        assert counts['matchesReproId_N64']==9
    else:
        assert 'matchesReproId_N64' not in sites
    return counts


def main(root):
    rows = json.loads((HERE/'measurements.json').read_text())
    prev = json.loads((OLD/'measurements.json').read_text())
    request = json.loads((HERE/'request.json').read_text())
    assert rows==json.loads((root/'measurements.json').read_text())
    assert len(rows)==len(prev)==len({r['key'] for r in rows})==101
    for i,(row,old) in enumerate(zip(rows,prev)):
        assert row['key']==old['key'] and row['before']==old['both'] and row['pass']
        assert all(row['both'][k]<=row['before'][k] for k in ('flash','ram'))
        if i>=8:
            continue
        for name in ('reports','database','hextext','positions','identity'):
            group = row[name]
            assert group['ram']==row['before']['ram']
            if name=='identity' and row['key'].endswith('-0'):
                assert group==row['before']
            else:
                assert group['flash']<row['before']['flash']
        folder = root/row['key']
        assert row==json.loads((root/f'shard-{i}.json').read_text())[0]
        guard = json.loads((folder/'both/protected-comparison.json').read_text())
        assert guard==row['guard'] and guard['status']=='ok'
        assert guard['head']==request['candidates'][0]['head'] and guard['baseline']==request['base']
        assert not any(guard[k] for k in ('support_changes','kernel_changes','pc_changes'))
        assert guard['compared_pc_function_count']>=24 and guard['compared_support_function_count']==11
        addr = R27['image'](folder,'before',row['before'])
        assert R27['image'](folder,'both',row['both'])==addr
        print(row['key'],hex(addr),check_calls(folder))


if __name__=='__main__':
    main(Path(sys.argv[1]))
