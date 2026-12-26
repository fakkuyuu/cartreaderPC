"""Compare R28 and R29 console events and test the actual unsigned carry path."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent))
from changes import BASE, SKETCH, source


def region(text, start, stop):
    pos = text.index(start)
    return text[pos:text.index(stop, pos)]


code = ''
for ref, ns in [(BASE, 'old'), ('HEAD', 'current')]:
    s = source(ref, SKETCH).decode().replace('\r\n', '\n')
    cpp = source(ref, 'PcStorage.cpp').decode().replace('\r\n', '\n')
    code += 'namespace '+ns+' {\n'
    code += region(cpp, 'void pcPrintFlash(', 'void pcMenuChar(')
    code += region(s, 'static void reportControlMode(', '#endif')
    code += 'void led(byte Color) {\n'+region(s, '  static byte lastReportedColor', '#endif')+'}\n'
    if ns == 'current':
        code += region(s, '// Only a mismatch calls', '// Reset the caller').replace('unsigned long&', 'uint32_t&')
        code += region(s, '// This line has a single space', 'void printBlankLine() {')
    code += '}\n'

with tempfile.TemporaryDirectory() as tmp:
    d = Path(tmp)
    (d/'actual.h').write_text(code)
    for flags in [[], ['-DENABLE_MD', '-DENABLE_SNES'], ['-DENABLE_N64', '-DENABLE_GBX', '-DENABLE_SMS']]:
        sp.run(['g++', '-std=gnu++11', '-Os', '-flto', '-Wall', '-Werror', *flags,
                '-I', d, here/'events.cpp', '-o', d/'test'], check=True)
        sp.run([d/'test'], check=True, timeout=30)
