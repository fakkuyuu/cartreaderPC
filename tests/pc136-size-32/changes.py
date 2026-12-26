"""Rebuild R32 from R31. The source coordinates refer only to the pinned base."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE = 'd9335d0398875e8af1f8b9a1ad159cff3dc77e4a'
ROOT = Path(__file__).resolve().parents[2]
HEADER = 'CompactState.h'
GROUPS = ('loads', 'stores', 'options')
TABS = 'Cart_Reader GB GBM GBS GBA MD N64 NGP PCE SFM SMS SNES SV VBOY WS FLASH'.split()
FILES = ('CompactLoops.h', 'PcStorage.cpp') + tuple(t+'.ino' for t in TABS)
FIELDS = ('cartSize', 'sramSize', 'writeErrors', 'fileSize')
# Locals and parameters sharing names with the globals.
SHADOW = {'GBA': [(1881,1976)], 'N64': [(1707,1769),(2269,2417)],
          'SMS': [(629,660)], 'MD': [(2840,3010)]}
# Leave direct access in sensitive loops, repro paths and surrounding setup.
# Direct comparisons immediately after storeCurrentFileSize let LTO omit fileSize.
DIRECT = {'PCE': {844}, 'SV': {373}, 'MD': {1194,1198,1802,1958}, 'VBOY': {466}, 'GBA': {752,2902,2905,3074},
          'N64': {3331,3347,3387,3446,3592,3594}}
SKIP = re.compile(r'^\s*[/#*]|"|(?:int|long|uint32_t|byte|uint16_t) (?:cartSize|sramSize|writeErrors|fileSize)\b'
                  r'|resetVerifyCount|countVerifyMismatch|storeCurrentFileSize|>>=|<<='
                  r'|(?:\+\+|--)(?:cartSize|sramSize|writeErrors|fileSize)')


@lru_cache(None)
def source(ref, name):
    return sp.check_output(['git', 'show', ref+':Cart_Reader/'+name], cwd=ROOT)


def convert(tab, line, i, mode):
    if i in DIRECT.get(tab, ()) or any(a <= i <= b for a,b in SHADOW.get(tab, ())):
        return line
    if SKIP.search(line):
        return line
    code, slash, comment = line.partition('//')
    for field in FIELDS:
        if field not in code:
            continue
        if (mode != 'loads' and field in ('cartSize','sramSize') and 'for (' not in code
                and not re.search(r'\bif\s*\(\s*\(\s*'+field+r'\s*=', code)):
            code = re.sub(r'\b'+field+r' = (?!=)([^;]+);', r'WRITE_STATE32('+field+r', \1);', code)
        if mode != 'stores':
            pattern = r'(?<![.>])(?<!WRITE_STATE32\()\b'+field+r'\b(?!\s*(?:[+\-*/|&^]?=(?!=)|\+\+|--))'
            code = re.sub(pattern, 'READ_STATE32('+field+')', code)
    return code+slash+comment


def pc(s):
    block = s[s.index('// R30. Restrict'):s.index('bool PC136_SD_OPT("no-gcse") HybridSdFs::beginPhysical')]
    s = s.replace(block, '')
    block = block.replace('R30. Restrict the SD setup and browser', 'R30/R32. Restrict the SD and browser')
    s = s.replace('bool HybridFsFile::open(const char*',
                  block+'bool PC136_SD_OPT("no-tree-fre") HybridFsFile::open(const char*')
    return s.replace('PC136_SD_OPT("no-split-wide-types") HybridSdFs::browserRequest',
                     'PC136_SD_OPT("no-split-wide-types,no-tree-dominator-opts") HybridSdFs::browserRequest')


def options(s):
    s = s.replace('22, 30 and 31.', '22, 30, 31 and 32.')
    assert s.rstrip().endswith('#endif')
    return s.rstrip()[:-6].rstrip()+'''

// R32. File selection and selected console routines.
void wait() __attribute__((optimize("no-reorder-blocks")));
// Moving loop invariants saves Flash on these four database readers.
#if !defined(ENABLE_JAGUAR) && !defined(ENABLE_TI99) && !defined(ENABLE_VIC20) && !defined(ENABLE_WSV)
void seek_first_letter_in_database(FsFile&,byte) __attribute__((optimize("no-move-loop-invariants")));
#endif
#ifdef ENABLE_PCE
void read_rom_PCE(void) __attribute__((optimize("no-tree-loop-optimize")));
#endif
#ifdef ENABLE_MSX
void readDataLine_MSX(FsFile&,void*) __attribute__((optimize("no-tree-ter")));
void setRomName_MSX(const char*) __attribute__((optimize("no-split-wide-types")));
static byte selectDisplaySizeR85_MSX(bool) __attribute__((optimize("no-move-loop-invariants")));
#endif
#ifdef ENABLE_SNES
static void verifySramRange_SNES(byte,long,long,bool,byte) __attribute__((optimize("no-tree-coalesce-vars")));
#endif
#ifdef ENABLE_GBX
void readBlock_EEP(word,word) __attribute__((optimize("no-gcse")));
#endif
#ifdef ENABLE_N64
void n64Menu() __attribute__((optimize("no-tree-reassoc")));
void writeMPK() __attribute__((optimize("no-tree-loop-optimize")));
#endif
#endif
'''


def rewrite(name, data, mode='both'):
    if mode == 'before':
        return data
    assert mode in GROUPS+('both',)
    s = data.decode().replace('\r\n', '\n')
    if name in ('CompactLoops.h', 'PcStorage.cpp'):
        if mode in ('options', 'both'):
            s = options(s) if name == 'CompactLoops.h' else pc(s)
    elif mode != 'options':
        s = ''.join(convert(name[:-4], line, i, mode) for i,line in enumerate(s.splitlines(True),1))
        if name == 'Cart_Reader.ino':
            s = s.replace('#include "CompactLoops.h"', '#include "CompactLoops.h"\n#include "CompactState.h"')
    return s.replace('\n', '\r\n' if b'\r\n' in data else '\n').encode()


if __name__ == '__main__':
    for name in FILES:
        old = source(BASE, name)
        new = rewrite(name, old)
        assert new != old, name
        if '--write' in sys.argv:
            (ROOT/'Cart_Reader'/name).write_bytes(new)
        else:
            assert new == source('HEAD', name), name
    if '--write' not in sys.argv:
        diff = sp.check_output(['git','diff','--name-only',BASE,'HEAD','--','Cart_Reader/',
                                ':!Cart_Reader/data/'], cwd=ROOT, text=True)
        assert set(diff.splitlines()) == {'Cart_Reader/'+n for n in (*FILES, HEADER)}
    print('R32 state accesses and optimizer edits reconstructed from R31.')
