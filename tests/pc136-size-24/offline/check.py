"""Compile R23 and R24 MD EEPROM code and actual LED predicates with host I/O stubs."""
import json
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
base=sys.argv[1] if len(sys.argv)>1 else json.loads((HERE.parent/'request.json').read_text())['base']


def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name+'.ino'],text=True,cwd=ROOT)


def eeprom(ref,namespace):
    text=source(ref,'MD')
    code=text[text.index('// EEPROM COMMANDS'):text.index('static void openMdBackupOutput()')]
    return 'namespace '+namespace+' {\n'+code+'}\n'


def predicates():
    # Match old and new lines by order, never by a hand-written equivalent expression.
    pairs=[]
    for name in ('MD','GBA','N64','PCE','SNES'):
        def lines(ref):
            text=source(ref,name)
            if name=='MD':
                text=text[:text.index('// EEPROM COMMANDS')]+text[text.index('void EepromFinish()'):]
            return text.splitlines()
        old,now=lines(base),lines('HEAD')
        assert len(old)==len(now)
        for i,(prior,line) in enumerate(zip(old,now)):
            if prior==line:
                continue
            assert 'blinkLED()' in line+now[i+1] and 'blinkLED()' in prior+old[i+1]
            var=re.search(r'uint16_t\((\w+)\) & 0x[03]FFFu',line)[1]
            def condition(s):
                s=s.split('blinkLED')[0]
                return re.sub(r'\b'+var+r'\b','addr',s[s.index('('):s.rindex(')')+1])
            pairs.append('assert(bool('+condition(prior)+') == bool('+condition(line)+'));')
    assert len(pairs)==16
    return 'void checkLed(uint32_t addr,bool physicalSd,bool activityLed) {\n'+'\n'.join(pairs)+'\n}\n'


with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/'selected.h').write_text(eeprom(base,'original')+eeprom('HEAD','candidate')+predicates())
    sp.run(['g++','-std=gnu++17','-O2','-Wall','-Werror','-I',d,HERE/'events.cpp','-o',d/'check'],check=True)
    sp.run([d/'check'],check=True,timeout=30)
