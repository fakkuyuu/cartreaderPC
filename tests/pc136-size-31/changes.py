"""Rebuild the three R31 edits from the R30 source, together or independently."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE = '297ccf77f1d6218c1c15ee969abe027adb2e6298'
ROOT = Path(__file__).resolve().parents[2]
SKETCH = 'Cart_Reader.ino'
HEADER = 'PackedMessages.h'
GROUPS = ('literals', 'phrases', 'options')
TABS = 'Cart_Reader GB GBM GBS GBA N64 NES MD MSX SMS WS SNES NGP ST SV SFM VBOY PCE FLASH'.split()
FILES = ('CompactLoops.h', 'SharedFlashText.h') + tuple(t+'.ino' for t in TABS)
CALLS = ('println_Msg print_Msg print_Error print_FatalError printLineAndRefresh printAndRefresh '
         'clearAndPrintFlashLine pcPrintFlash pcPrintlnFlash').split()
START = r'\b(' + '|'.join(CALLS) + r')\(\s*'
LITERAL = re.compile(START + r'F\("([ -!#-\[\]-~]+)"\)\s*\)')
PHRASE = re.compile(START + r'FS\(SharedFlashText::(\w+)\)\s*\)')
DEFINITION = re.compile(r'static const char (\w+)\[\] PROGMEM = "([^"\\]*)";')
# Preserve the R16 NES mapper/file and LED fixtures and the R29 control
# report exactly. These line numbers refer only to the pinned R30 source.
EXCLUDE = {'Cart_Reader.ino': {1375, 4542}, 'NES.ino': {1357, *range(2182, 4300)}}
SELECT = '#include "PackedMessages.h"\n'


@lru_cache(None)
def source(ref, name):
    return sp.check_output(['git', 'show', ref+':Cart_Reader/'+name], cwd=ROOT)


def original(name):
    return source(BASE, name).decode().replace('\r\n', '\n')


def eligible(t):
    return len(t) >= 4 and not t.startswith(('Press Button..', 'Select fil'))


@lru_cache(None)
def phrases():
    defs = dict(DEFINITION.findall(original('SharedFlashText.h')))
    names = set()
    for tab in TABS:
        name = tab+'.ino'
        for i, line in enumerate(original(name).splitlines(), 1):
            if line.strip().startswith('//') or i in EXCLUDE.get(name, ()):
                continue
            for _, key in PHRASE.findall(line):
                # R22 checks the exact call targets in the NES programmer.
                if key != 'textWriteError' and eligible(defs.get(key, '')):
                    names.add(key)
    return names


def convert(name, s, mode):
    def lit(match):
        call, text = match.groups()
        return f'{call}(UI_TEXT("{text}"))' if eligible(text) else match[0]

    def phrase(match):
        call, key = match.groups()
        return f'{call}(UI_SHARED({key}))' if key in phrases() else match[0]

    if name == 'SharedFlashText.h':
        if mode != 'literals':
            for key in phrases():
                s = s.replace('static const char '+key+'[]', 'static constexpr char '+key+'[]')
        return s
    lines = s.splitlines(True)
    for i, line in enumerate(lines, 1):
        if line.strip().startswith('//') or i in EXCLUDE.get(name, ()):
            continue
        if mode != 'phrases':
            line = LITERAL.sub(lit, line)
        if mode != 'literals':
            line = PHRASE.sub(phrase, line)
        lines[i-1] = line
    s = ''.join(lines)
    if name == SKETCH:
        anchor = '#include "CompactOperations.h"\n'
        assert s.count(anchor) == 1
        s = s.replace(anchor, anchor+SELECT)
    return s


def options(s):
    flags = {
        'n64ControllerMenu': 'no-gcse', 'smsMenu': 'no-gcse', 'gbxMenu': 'no-gcse',
        'enterWsSystemMenuR51': 'no-tree-loop-optimize', 'getCartInfo_GB': 'no-reorder-blocks',
        'setup_Snes': 'no-tree-dominator-opts', 'fileBrowser': 'no-gcse',
        'draw_progressbar': 'no-reorder-blocks', 'calculateCRC': 'no-tree-dominator-opts',
        'read369in1': 'no-ivopts', 'flashRepro_GBA': 'no-split-wide-types', 'wsMenu': 'no-gcse',
        'questionBox_Display': 'no-move-loop-invariants',
    }
    for name, flag in flags.items():
        s, n = re.subn(r'\b'+name+r'\([^;]+?optimize\("[^"]+', lambda m: m[0]+','+flag, s)
        assert n == 1, (name, n)
    for anchor, decl in [
        ('static void readMappedBanksR89_MSX',
         '// The MSX-only image is 70 bytes smaller with the default. Limit this\n'
         '// option to the measured combinations that also include SNES.\n'
         '#if defined(ENABLE_SNES)\n'
         'void readROM_MSX() __attribute__((optimize("no-split-wide-types")));\n'
         '#endif'),
        ('void setup_Snes()', 'void readROM_SNES() __attribute__((optimize("no-tree-dominator-opts")));'),
        ('void gbSmartGameMenu()', 'bool gbxFlashCFI() __attribute__((optimize("no-tree-ter")));')
    ]:
        assert s.count(anchor) == 1
        s = s.replace(anchor, decl+'\n'+anchor)
    return s.replace('measured in tests/pc136-size-22.', 'measured in PC136 rounds 22, 30 and 31.')


def rewrite(name, data, mode='both'):
    if mode == 'before':
        return data
    assert mode in GROUPS+('both',)
    s = data.decode().replace('\r\n', '\n')
    if name == 'CompactLoops.h':
        if mode in ('options', 'both'):
            s = options(s)
    elif mode != 'options':
        s = convert(name, s, mode)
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
    print('R31 message and optimizer edits reconstructed from R30.')
