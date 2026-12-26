"""Test the actual constexpr encoder, Flash reader, UI outputs and raw paths."""
import json
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from changes import ROOT, TABS, phrases, source

text = '\n'.join(source('HEAD', name+'.ino').decode() for name in TABS)
literals = re.findall(r'UI_TEXT\((".*?")\)', text)
shared = re.findall(r'UI_SHARED\((\w+)\)', text)
assert text.count('UI_TEXT(') == len(literals) > 300
assert text.count('UI_SHARED(') == len(shared) and set(shared) == phrases()
print(f'R31: {len(literals)} literal and {len(shared)} shared sites, {len(set(shared))} named phrases')
# A three-bit space moves the first symbol to each possible bit offset.
alphabet = ''.join(map(chr, range(32, 127)))
cases = sorted(set(literals)) + [json.dumps(' '*n + alphabet) for n in range(8)]
cases.extend(json.dumps(' '*n) for n in range(8))
checks = [f'check(UI_TEXT({s}), {s});' for s in cases]
checks += [f'check(UI_SHARED({k}), SharedFlashText::{k});' for k in sorted(set(shared))]
with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work/'messages.inc').write_text('\n'.join(checks)+'\n')
    for flags in ([], ['-DSMALL'], ['-DPC136_DISABLE_AUTO_OPTIMIZE']):
        sp.run(['g++', '-std=gnu++11', '-Os', '-Wall', '-Werror', *flags,
                '-I', ROOT/'Cart_Reader', '-I', ROOT/'.github/scripts/pc136-host',
                '-I', work, HERE/'events.cpp', '-o', work/'events'], check=True)
        sp.run([work/'events'], check=True, timeout=30)
        print('PASS', len(checks), 'messages', flags or ['packed', 'output events'])
