"""Rebuild R21 edits from the pinned R20 files for each measurement."""
from collections import Counter
from pathlib import Path
import re
import subprocess
import sys

BASE = '6412c4d1f840731022629947d5bb65a8fd442a5e'
FILES = 'Cart_Reader FLASH GB GBA GBS GBM N64 NES MD SFM SNES SMS SV ST PCE MSX VBOY WS NGP'.split()
# Pinned R20 line numbers inside the R6/R9/R11 hardware trace fixtures and
# R16's mapper and filename checks. Leave these command sequences untouched.
KEEP = {'NES': {602} | set(range(1300,1450)) | set(range(2170,4400)),
        'MD': {309,1946,2828}, 'GBM': {635},
        # R20 already folds refreshMenuP17_PCE into clearAndUpdateDisplay.
        # Calling one from the other would leave an extra AVR jump.
        'PCE': {91}}
STORAGE = {
    'EEPROM_readAnything(0, foldern);': 'loadDumpFolderNumber();',
    'fileSize = myFile.fileSize();': 'storeCurrentFileSize();',
}
CLEAR = {
    'print_Msg': 'clearAndPrintFlash',
    'println_Msg': 'clearAndPrintFlashLine',
    'printLineAndRefresh': 'clearAndRefreshFlashLine',
}
PAIRS = {
    'printOkLine();': 'showOkAndUpdate();',
    'display_Clear();': 'clearAndUpdateDisplay();',
    'printBlankLine();': 'blankLineAndUpdate();',
    'printDoneLine();': 'showDoneAndUpdate();',
}


def source(ref, name):
    return subprocess.check_output(['git','show',ref+':Cart_Reader/'+name+'.ino'])


def rewrite(name, data, mode='both', counts=None):
    if mode == 'before':
        return data
    if counts is None:
        counts = Counter()
    out = []
    lines = data.decode().splitlines(keepends=True)
    i = 0
    while i < len(lines):
        line = lines[i]
        i += 1
        body = line.strip()
        if name == 'Cart_Reader' and body == 'int foldern;':
            out.append(line)
            out.append(line.replace(body, '#include "CompactOperations.h"'))
            continue
        if i in KEEP.get(name, ()):
            out.append(line)
            continue
        new = None
        if mode in ('storage','both'):
            new = STORAGE.get(body)
            if name in ('GBA','N64','SNES') and re.fullmatch(r'myFile\.seekCur\((1|2|7|9|12|18)\);',body):
                new = body.replace('myFile.seekCur', 'skipDatabaseBytes')
        if mode in ('display','both'):
            next_line = lines[i].strip() if i < len(lines) else ''
            if body == 'println_Msg("");':
                new = 'printEmptyRamLine();'
            elif body in PAIRS and name != 'Cart_Reader' and next_line == 'display_Update();':
                new = PAIRS[body]
                i += 1
            elif body == 'display_Clear();':
                match = re.fullmatch(r'(print_Msg|println_Msg|printLineAndRefresh)\(((?:F\(".*"\)|FS\([\w:]+\)))\);',next_line)
                if match:
                    new = CLEAR[match[1]]+'('+match[2]+');'
                    i += 1
        if new:
            counts[new.split('(')[0]] += 1
            line = line.replace(body,new)
        out.append(line)
    return ''.join(out).encode()


if __name__=='__main__':
    counts = Counter()
    for name in FILES:
        path = Path('Cart_Reader',name+'.ino')
        data = source(sys.argv[1] if len(sys.argv)>1 else BASE,name)
        expected = rewrite(name,data,counts=counts)
        if '--write' in sys.argv:
            path.write_bytes(expected)
        assert path.read_bytes().replace(b'\r\n',b'\n') == expected.replace(b'\r\n',b'\n'),name
    print('R21 replacements',dict(counts))
