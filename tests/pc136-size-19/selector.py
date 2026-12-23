"""Check the cached and trial selectors without invoking the AVR compiler."""
from pathlib import Path
from tempfile import TemporaryDirectory
import json
import re
import subprocess

from manifest import OLD, SRC
from policy import decisions, shortlist
from sweep import NAMES, plan

picked = decisions()
focused = set(shortlist(json.loads((OLD/'trials.json').read_text())))
header = (SRC/'AutoOptimize.h').read_text().replace('#pragma once','')
profiles = plan()


def control(row, mode):
    active = set(row['systems'])
    if row['flash']:
        active.add('FLASH')
    if 'CPS3' in active:
        active |= {'FLASH8','FLASH16'}
    defines = {row['board']} | {'ENABLE_'+name for name in active}
    begin = '\n'.join('#define '+name for name in sorted(defines))
    end = '\n'.join('#undef '+name for name in sorted(defines|{'PC136_LOCAL_CHOICE'}))
    if mode is None:
        desired = picked[row['key']]['winner']
        targets = row['targets']
    else:
        desired = ('baseline','focused','all')[mode]
        targets = row['systems']
    functions = {fn for system in targets for fn in NAMES[system].split()}
    if desired=='baseline':
        functions.clear()
    elif desired=='focused':
        functions &= focused
    if 'NES' in active:
        functions.add('dispatchPrg_NES')
    return '\n'.join((begin, header, end)),functions


with TemporaryDirectory() as directory:
    for mode in [None,0,1,2]:
        tests = [control(row,mode) for row in profiles]
        (Path(directory)/'PC136Choice.h').write_text('// R18\n' if mode is None else f'#define PC136_LOCAL_CHOICE {mode}\n')
        cmd=['cpp','-P','-undef','-I',directory,'-D__GNUC__=15','-D__GNUC_MINOR__=2',
             '-D__AVR_ATmega2560__','-DSPI_DRIVER_SELECT=3','-DPC_MENU',
             '-DPC_DUAL_STORAGE','-DPC136_PORTABLE_LOCAL','-']
        text = '\nNEW_CASE\n'.join(case for case,_ in tests)
        sections=subprocess.check_output(cmd,input=text,text=True).split('NEW_CASE')
        assert len(sections)==101
        for row, section, (_, expected) in zip(profiles,sections,tests):
            names=set(re.findall(r'void (\w+)\(',section))
            assert names==expected, (row['key'],mode,names^expected)
print('PASS 404 selections including all 101 presets and explicit local overrides')
