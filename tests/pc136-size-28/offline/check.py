"""Exercise the real helpers in shared and inline builds and compare the SD messages."""
from pathlib import Path
import subprocess as sp
import tempfile
import sys

here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parent))
from changes import BASE, source, SKETCH

def region(text,a,b):
    i=text.index(a)
    return text[i:text.index(b,i)]

base=sys.argv[1] if len(sys.argv)>1 else BASE
def read(name):
    return (here.parents[2]/'Cart_Reader'/name).read_text()

s=read(SKETCH)
code=region(s,'void __attribute__((noinline)) formatFixedHex(', 'void __attribute__((noinline)) browseRootFileWithPathAndClear')
code+=region(s,'void skip_line(FsFile* readfile) {','void rewind_line(')
code+=region(read('N64.ino'),'// Match the complete secondary ID,','void idFlashrom_N64() {')
code+=region(read('PcStorage.cpp'),'void pcPrintFlash(const __FlashStringHelper* text) {','static uint8_t* sharedFileCache')
for ns,t in [('old',source(base,'ZZ_StandaloneAuto.ino').decode().replace('\r\n','\n')),('current',read('ZZ_StandaloneAuto.ino'))]:
    code+='namespace '+ns+' {\n'+region(t,'// Only the primary writable myFile','bool standaloneRightDown()')+'}\n'

with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/'helpers.h').write_text(code)
    for modules in [[],['GBX','N64','NES','SNES','NGP','SFM']]:
        sp.run(['g++','-std=gnu++11','-Os','-flto','-Wall','-Werror',
                *['-DENABLE_'+n for n in modules],'-I',d,here/'events.cpp','-o',d/'test'],check=True)
        sp.run([d/'test'],check=True,timeout=30)
