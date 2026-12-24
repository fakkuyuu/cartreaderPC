"""Check R21 ELF/HEX and the AVR calls after extracting the eight primary shards."""
import json
from pathlib import Path
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
previous = runpy.run_path(str(HERE.parent/'pc136-size-20/offline/verify.py'))


def operations(folder):
    dump = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    symbols = (folder/'both/avr-nm.txt').read_text()
    sizes = {name:(int(addr,16),int(size,16)) for addr,size,name in
             re.findall(r'^(\w+) (\w+) [Tt] (.+)$',symbols,re.M)}
    expected = {
        'loadDumpFolderNumber': ['EEPROM_readAnything'],
        'skipDatabaseBytes': ['HybridFsFile::seekCur'],
        'storeCurrentFileSize': ['HybridFsFile::fileSize'],
        'printEmptyRamLine': ['println_Msg(char const*)'],
        'clearAndPrintFlash': ['display_Clear', 'print_Msg(__FlashStringHelper const*)'],
        'clearAndPrintFlashLine': ['display_Clear', 'println_Msg(__FlashStringHelper const*)'],
        'clearAndRefreshFlashLine': ['display_Clear', 'printLineAndRefresh'],
    }
    found = {}
    for name,targets in expected.items():
        matches = [v for n,v in sizes.items() if n.startswith(name+'(')]
        if not matches and name == 'storeCurrentFileSize' and folder.name.startswith('basic-') and folder.name.endswith('-0'):
            continue
        assert len(matches)==1,(name,matches)
        addr,size = matches[0]
        start = dump.index(f'{addr:08x} <{name}(')
        calls = []
        for line in dump[start:start+4000].splitlines():
            ins = re.match(r'^\s*([a-f0-9]+):\s',line)
            if ins and int(ins[1],16)>=addr+size:
                break
            call = re.search(r'\br?(?:call|jmp)\s[^<]*<(.+)>',line)
            if call and not call[1].startswith(('.Loc.', '__prologue_saves__', '__epilogue_restores__')):
                calls.append(call[1])
        assert len(calls)==len(targets) and all(t in c for t,c in zip(targets,calls)),(name,calls)
        found[name] = size
    return found


def check(folder, row):
    for mode in ('before','both'):
        previous['verify'](folder,mode,row[mode],245760 if 'HW3' in folder.name else 253952)
    previous['wrappers'](folder)
    print('PASS',folder.name,row['both']['flash'],row['both']['ram'],operations(folder))


if __name__ == '__main__':
    root = Path(sys.argv[1])
    rows = json.loads((HERE/'measurements.json').read_text())
    assert rows == json.loads((root/'measurements.json').read_text())
    assert len(rows)==101 and all(r['pass'] for r in rows)
    for i,r in enumerate(rows[:8]):
        assert r == json.loads((root/f'shard-{i}.json').read_text())[0]
        check(root/r['key'],r)
