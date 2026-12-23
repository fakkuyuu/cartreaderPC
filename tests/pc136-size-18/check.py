"""Host selector checks and linked R17 regression checks."""
from pathlib import Path
import json
import re
import runpy
import subprocess
import sys

HERE = Path(__file__).resolve().parent


def linked(before, after):
    count = runpy.run_path(str(HERE.parent/'pc136-size-17/check-prg.py'))['count']
    base, head = count(before), count(after)
    (after/'prg.json').write_text(json.dumps(dict(base=base,head=head),indent=2)+'\n')
    for entry in (base,head):
        dispatch = entry['dispatchPrg_NES(unsigned char, int)']
        assert dispatch['ldd']==dispatch['std']==0
    for field in ('size','ldd','std'):
        assert head['total'][field] <= base['total'][field], field
    print('PRG',base['total'],head['total'])
    from policy import decisions
    data = json.loads((after.parent/'result.json').read_text(encoding='utf-8-sig'))
    label = {'standard6':'basic','fast14':'usual'}[data['profile']]
    key = f"{label}-{data['board']}-{int(data['repro']=='on')}"
    rule = decisions()[key]
    for image, variant in zip(data['builds'], ('baseline',rule['winner'])):
        actual = (image['endExclusive'],image['ram'])
        assert actual == rule[variant], (key,variant,actual,rule[variant])
    print('R18_POLICY',key,rule['winner'],rule[rule['winner']])


def host():
    from sweep import plan, configure, CONFIG, BASIC, USUAL, CORES, NAMES
    from policy import render, HEADER, select, decisions, samples
    from report import report
    assert HEADER.read_text()==render()
    assert select((200,10),(190,11),(195,10),250)=='focused'
    assert select((200,10),(200,10),(200,10),250)=='baseline'
    assert select((200,10),(185,10),(195,10),250)=='all'
    picks = decisions()
    assert len(picks)==101
    def modules(r):
        return (set(r['systems']) | ({'FLASH'} if r['flash'] else set())
                | ({'FLASH8','FLASH16'} if 'CPS3' in r['systems'] else set()))

    expected = {}
    for row, measurement in samples():
        mode = picks[row['key']]['winner']
        names = set()
        if mode=='all':
            names.update(fn for k in row['targets'] for fn in NAMES[k].split())
        elif mode=='focused':
            names.update('gbaMenu gbxMenu n64Menu nesMenu readCHR smsMenu snesMenu'.split())
            if 'WS' in row['systems']:
                names.add('wsMenu')
        assert bool(names)==(measurement['decision']=='shortlist')
        expected[(row['board'],frozenset(modules(row)))] = names
    assert len(expected)==101
    for mode in ['survey','pairs']:
        rows = plan(mode)
        for r in rows:
            configure(r,CONFIG)
        control = dict(flash=200000,ram=4500)
        data = [dict(**r,base=control,trial=dict(flash=199990,ram=4500)) for r in rows]
        data[0]['trial']['ram']+=1
        data[1]['trial'] = dict(error='test failure')
        data[2]['trial'] = control
        out = report(data,mode)
        assert [x['decision'] for x in out['rows'][:4]] == ['ram-growth','error','keep','shortlist']
        for d in data:
            d['trial']=control
        assert report(data,mode)['pairs']==990
        assert len(plan('pairs'))==990
    # Use one preprocessor invocation with a fresh macro set per sample.
    def sample(group, board='HW3', minor=2, driver=3, disabled=False):
        flags = {board,'PC_MENU','PC_DUAL_STORAGE','__AVR_ATmega2560__'}|{'ENABLE_'+x for x in group}
        if disabled:
            flags.add('PC136_DISABLE_AUTO_OPTIMIZE')
        lines = [f'#define {k}' for k in sorted(flags)]
        lines += [f'#define SPI_DRIVER_SELECT {driver}',f'#define __GNUC_MINOR__ {minor}',
                  HEADER.read_text().replace('#pragma once','')]
        lines += ['#undef '+k for k in sorted(flags|{'SPI_DRIVER_SELECT','__GNUC_MINOR__'})]
        names = {'dispatchPrg_NES'} if 'NES' in group and minor==2 and not disabled else set()
        if minor==2 and driver==3 and not disabled:
            names.update(expected.get((board,frozenset(group)),set()))
        return '\n'.join(lines),names
    tests = [sample(modules(r),r['board']) for r in plan()+plan('pairs')]
    tests += [sample(USUAL, minor=1),sample(USUAL,driver=0),sample(BASIC,disabled=True),
              sample(BASIC,board='HW4'),sample(USUAL|{'FLASH8'}),sample(BASIC-{'NES'})]
    tests.extend(sample(USUAL^{k}) for k in CORES)
    tests.extend(sample(BASIC|{k}) for k in ['FLASH8','FLASH16','CONTROLLERTEST'])
    code = '#define __GNUC__ 15\n'+'\nNEXT_CASE\n'.join(x for x,_ in tests)
    actual = subprocess.check_output(['cpp','-undef','-P','-'],input=code,text=True).split('NEXT_CASE')
    assert len(actual)==len(tests)
    for i,(part,(_,want)) in enumerate(zip(actual,tests)):
        got=set(re.findall(r'void (\w+)\(',part))
        assert got==want,(i,got,want)
    print('PASS',len(tests),'selector cases, survey coverage and scoring')


if __name__=='__main__':
    if len(sys.argv)==3:
        linked(*map(Path,sys.argv[1:]))
    else:
        host()
