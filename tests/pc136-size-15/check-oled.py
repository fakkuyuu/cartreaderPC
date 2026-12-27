"""Compare the HW3 driver with the actual R14 font and U8g2 C sources."""
import json
from pathlib import Path
import re
from subprocess import run
import sys
import tempfile

here = Path(__file__).resolve().parent
lib, results = (Path(p).resolve() for p in sys.argv[1:3])
base = sys.argv[3] if len(sys.argv) > 3 else json.loads((here/'request.json').read_text())['base'][:8]
symbols = (results/f'{base}-symbols.txt').read_text(encoding='utf-8-sig')
m = re.search(r'^(\d+) +(\d+) +[tT] u8g2_font_haxrcorp4089_tr\s*$', symbols, re.M)
assert m, 'No baseline font'
address, size = map(int, m.groups())
font = (results/f'{base}-loader-check.bin').read_bytes()[address:address+size]
assert len(font) == size and font[0] == 95
sources = """u8g2_setup u8g2_buffer u8g2_cleardisplay u8g2_font u8g2_box
u8g2_line u8g2_hvline u8g2_ll_hvline u8g2_intersection u8x8_setup u8x8_cad
u8x8_8x8 u8x8_gpio u8x8_byte u8x8_display u8x8_d_ssd1306_128x64_noname""".split()

with tempfile.TemporaryDirectory() as tmp:
    directory = Path(tmp)
    (directory/'avr').mkdir()
    (directory/'avr/pgmspace.h').write_text("""#pragma once
#define PROGMEM
#define pgm_read_byte(p) (*(p))
#define pgm_read_word(p) (uint16_t((p)[0]) | (uint16_t((p)[1]) << 8))
""")
    (directory/'Wire.h').write_text('// provided by the test harness\n')
    (directory/'font.inc').write_text(','.join(map(str, font)))
    flags = ['-Os', '-flto', '-I.', '-I'+str(lib)]
    if '--packed' in sys.argv[4:]:
        flags.append('-DPC136_PACKED_FONT')
    if '--lcd' in sys.argv[4:]:
        flags.append('-DTEST_LCD')
        sources.append('u8x8_d_st7567')
    if '--controller' in sys.argv[4:]:
        sources.append('u8g2_circle')
        flags.extend(['-DENABLE_CONTROLLERTEST', '-DENABLE_N64'])
    run(['gcc', *flags, '-c', *(str(lib/(s+'.c')) for s in sources)], cwd=tmp, check=True)
    exe = directory/'compare.exe'
    if '--reader-bus' in sys.argv[4:]:
        flags.extend(['-DPC136_READER_BUS', '-DTEST_OLED', '-I'+str(here.parent/'pc136-size-39/mock')])
    run(['g++', '-std=gnu++11', *flags, '-I'+str(here.parents[1]/'Cart_Reader'),
         str(here/'compare.cpp'), *(s+'.o' for s in sources), '-o', str(exe)], cwd=tmp, check=True)
    run([str(exe)], check=True, timeout=90)
