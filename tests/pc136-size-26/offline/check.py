"""Exercise the actual R26 helpers with shared and inline implementations."""
from pathlib import Path
import subprocess as sp
import tempfile

here=Path(__file__).resolve().parent
root=here.parents[2]
s=(root/'Cart_Reader/Cart_Reader.ino').read_text()
menu=s[s.index('// Share only the coordinates.'):s.index('static void progressbarMessage(')]
ui=s[s.index('// Keep short wrappers inline'):s.index('// Keep the file object')]
with tempfile.TemporaryDirectory() as temp:
    d=Path(temp)
    (d/'selected.h').write_text(menu+ui)
    for flags in [['-DENABLE_OLED'],['-DENABLE_LCD','-DENABLE_N64','-DENABLE_GBX','-DENABLE_NES']]:
        sp.run(['g++','-std=gnu++11','-Os','-flto','-Wall','-Werror','-I',d,'-I.github/scripts/pc136-host',
                '-ICart_Reader',*flags,here/'events.cpp','Cart_Reader/CompactText.cpp','-o',d/'test'],cwd=root,check=True)
        sp.run([d/'test'],check=True,timeout=30)
