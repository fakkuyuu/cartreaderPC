"""Confirm the selected sites preserve their expressions, then test accesses and fallbacks."""
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from changes import BASE, ROOT, TABS, source

# Reverse the actual changes independently of the source selection logic.
loads = stores = 0
for tab in TABS:
    name = tab+'.ino'
    original = source(BASE,name).decode().replace('\r\n','\n')
    edited = (ROOT/'Cart_Reader'/name).read_text(encoding='utf-8')
    edited = edited.replace('#include "CompactState.h"\n', '')
    edited, n = re.subn(r'READ_STATE32\((cartSize|sramSize|fileSize|writeErrors)\)', r'\1', edited)
    loads += n
    edited, n = re.subn(r'WRITE_STATE32\((cartSize|sramSize), ([^;]+)\);', r'\1 = \2;', edited)
    stores += n
    assert original == edited, name
assert (loads, stores) == (287, 44)

with tempfile.TemporaryDirectory() as d:
    exe = Path(d)/'access'
    for flags in ([], ['-DMOCK_AVR'], ['-DMOCK_AVR','-DPC136_DISABLE_AUTO_OPTIMIZE']):
        sp.run(['g++', '-std=gnu++11', '-Os', '-Wall', '-Werror', *flags,
                '-I', ROOT/'Cart_Reader', HERE/'events.cpp', '-o', exe], check=True)
        sp.run([exe], check=True)
print('R32 state reads', loads, 'assignments', stores, 'and three access modes OK')
