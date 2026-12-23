"""Generate the R18 candidate from measured whole-image trials.
A separate paired run has to approve the combined result for each profile.
"""
import csv
import json
from pathlib import Path
import sys
from sweep import CORES, EXTRA, FLAG, NAMES, ROOT, declarations, plan

HERE = Path(__file__).resolve().parent
HEADER = ROOT/'Cart_Reader/AutoOptimize.h'


def shortlist(data):
    # Only take single-function wins. Never add separate byte deltas.
    candidates = {fn for names in NAMES.values() for fn in names.split()}
    return sorted(r['label'] for r in data['trials']
                  if r['label'] in candidates and r['flash'] < data['flash']
                  and r['ram'] <= data['ram'] and r['prg'] <= 4648
                  and r['ldd'] == r['std'] == 0)


def select(base, all_menus, focused, limit):
    # Prefer unchanged code in a tie. Reject RAM regressions and loader overflow.
    legal = [(size,order,name) for order,(name,(size,ram)) in enumerate(
        [('baseline',base),('focused',focused),('all',all_menus)])
        if size<=limit and ram<=min(base[1],8192)]
    if not legal:
        raise ValueError("no fitting profile")
    return min(legal)[2]


def samples():
    with (HERE/'survey.csv').open() as f:
        rows = list(csv.DictReader(f))
    expected = plan()
    assert len(rows) == len(expected)
    for spec, row in zip(expected, rows):
        assert spec['key']==row['key'] and spec['board']==row['board']
        assert str(spec['flash'])==row['flash_write']
        assert spec['systems']==row['systems'].split('+')
        yield spec, row


def decisions():
    measured = json.loads((HERE/'focused.json').read_text())['profiles']
    results = {}
    for spec, r in samples():
        key = r['key']
        base = (int(r['before']),int(r['ram_before']))
        full = (int(r['after']),int(r['ram_after']))
        filtered = base
        if key in measured:
            m = measured[key]
            assert m['before']==base[0]
            filtered = (m['after'],m['ram'])
        winner = select(base,full,filtered,245760 if spec['board']=='HW3' else 253952)
        results[key] = dict(winner=winner, baseline=base, all=full, focused=filtered)
    assert len(measured)==8 and set(measured)=={r['key'] for r in plan()[:8]}
    return results


# Each bit represents one selector in Config.h. Only preprocessor expressions
# are emitted. Exact matching keeps partial matches and untested mixes out.
BITS = ['ENABLE_'+k for k in CORES+sorted(EXTRA)] + ['HW5']


def mask(spec):
    enabled = {'ENABLE_'+x for x in spec['systems']} | {spec['board']}
    if spec['flash']:
        enabled.add('ENABLE_FLASH')
    if 'CPS3' in spec['systems']:
        enabled.update(['ENABLE_FLASH8','ENABLE_FLASH16'])
    return sum(1 << i for i,k in enumerate(BITS) if k in enabled)


def render():
    picks = decisions()
    focused = shortlist(json.loads((HERE/'trials.json').read_text()))
    groups = {'FOCUSED':[], 'ALL':[], 'ADDON':[]}
    seen = set()
    for spec in plan():
        bits = mask(spec)
        assert bits not in seen
        seen.add(bits)
        option = picks[spec['key']]['winner']
        if option=='baseline':
            continue
        dependencies = set(spec['systems']) - set(spec['targets'])
        assert dependencies <= {'SNES'}
        mode = 'ADDON' if dependencies else option.upper()
        groups[mode].append(f'PC136_AUTOKEY == 0x{bits:013X}ULL')
    lines = [f'''#pragma once
// Generated from measured programs by tests/pc136-size-18/policy.py.
// Include after OSCR.h. No IDE changes, runtime lookup or extra flash table.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \\
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE)

// Keep R17's PRG optimization independent of the console mix.
#ifdef ENABLE_NES
static void dispatchPrg_NES(uint8_t, int) __attribute__((optimize("{FLAG}")));
#endif

#if (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \\
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3
// R19 only supplies this file inside the current build directory. With no
// local result (including the original IDE) the measured R18 rules still apply.
#ifdef PC136_PORTABLE_LOCAL
#include <PC136Choice.h>
#endif
#if defined(PC136_LOCAL_CHOICE)
#if PC136_LOCAL_CHOICE == 1
#define PC136_AUTO_FOCUSED
#elif PC136_LOCAL_CHOICE == 2
#define PC136_AUTO_ALL
#elif PC136_LOCAL_CHOICE != 0
#error Invalid PC136 local selection
#endif
#else
// A new combination falls back to R17. Compare the entire key including
// HW5, Flash, programmer and controller options, even for a single system.''']
    names = []
    for i,flag in enumerate(BITS):
        name = f'PC136_OPT_{i}'
        names.append(name)
        lines.extend(['#ifdef '+flag, f'#define {name} (1ULL << {i})',
                      '#else', f'#define {name} 0ULL', '#endif'])
    lines.append('#define PC136_AUTOKEY ('+' | \\\n    '.join(
        ' | '.join(names[i:i+5]) for i in range(0,len(names),5))+')')
    for mode, tests in groups.items():
        if tests:
            lines.extend(['', '#if '+' || \\\n    '.join(tests),
                          f'#define PC136_AUTO_{mode}', '#endif'])
    lines += ['#undef PC136_AUTOKEY']+['#undef '+name for name in names]
    lines += ['#endif  // PC136_LOCAL_CHOICE', '', '// ADDON includes SNES as a dependency without changing its menu.',
              '#if defined(PC136_AUTO_ALL) || defined(PC136_AUTO_ADDON) || defined(PC136_AUTO_FOCUSED)']
    for k in CORES:
        if not any(k in spec['targets'] and picks[spec['key']]['winner']!='baseline'
                   for spec in plan()):
            continue
        check = '#if defined(ENABLE_'+k+')'
        if k=='SNES':
            check+=' && !defined(PC136_AUTO_ADDON)'
        lines.append(check)
        for fn in NAMES[k].split():
            if fn not in focused:
                lines.append('#ifndef PC136_AUTO_FOCUSED')
            lines.append(declarations([fn]).rstrip())
            if fn not in focused:
                lines.append('#endif')
        lines.append('#endif')
    lines += ['#endif'] + ['#undef PC136_AUTO_'+mode for mode in groups]
    lines += ['#endif', '#endif','']
    return '\n'.join(lines)


if __name__ == '__main__':
    source = render()
    if sys.argv[1:] == ['--write']:
        HEADER.write_bytes(source.encode())
    elif HEADER.read_text() != source:
        raise SystemExit('AutoOptimize.h differs from the surveyed selection')
