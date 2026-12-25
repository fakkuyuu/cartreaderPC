"""Exercise R27 code extracted from the sketch and the PC storage implementation."""
from pathlib import Path
import subprocess as sp
import tempfile

here=Path(__file__).resolve().parent
root=here.parents[2]
sketch=(root/'Cart_Reader/Cart_Reader.ino').read_text()
cpp=(root/'Cart_Reader/PcStorage.cpp').read_text()


def section(text,first,stop):
    a=text.index(first)
    return text[a:text.index(stop,a)]


code=section(cpp,'void pcMenuChar(char value) {','static uint8_t* sharedFileCache')
code+=section(sketch,"// Reset the caller's entire", '// Count the modules that share')
code+=section(sketch,'static void advanceDumpFolderNumber() __attribute__','void printAndIncrementFolder(')
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    (folder/'operations.h').write_text(code)
    for flags in [[],['-DENABLE_NES','-DENABLE_N64','-DENABLE_GBX'],['-DENABLE_MD','-DENABLE_SNES']]:
        exe=folder/'test'
        sp.run(['g++','-std=gnu++11','-Wall','-Werror','-Os','-flto','-I',folder,*flags,
                here/'events.cpp','-o',exe],check=True)
        sp.run([exe],check=True,timeout=30)
