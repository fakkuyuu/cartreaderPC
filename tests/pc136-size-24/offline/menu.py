"""Compare every menu call site and check both helpers with a counted input stream."""
import json
from pathlib import Path
import subprocess as sp
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
base=sys.argv[1] if len(sys.argv)>1 else json.loads((HERE.parent/'request.json').read_text())['base']


def source(ref):
    return sp.check_output(['git','show',ref+':Cart_Reader/Cart_Reader.ino'],text=True,cwd=ROOT)


old,now=source(base),source('HEAD')
helpers=now[now.index('// Only menu input.'):now.index('// Operation mode\nCORES mode')]
sites=now.replace(helpers,'')
assert sites.count('readPcMenuByte()')==19 and sites.count('pcMenuInputReady()')==15
sites=sites.replace('readPcMenuByte()','PcConsole.read()')
sites=sites.replace('while (!pcMenuInputReady())','while (PcConsole.available() == 0)')
sites=sites.replace('pcMenuInputReady()','PcConsole.available()')
assert sites==old

code="""
#include <cassert>
struct {
    int value,reads,polls;
    int read(){ ++reads; return value; }
    int available(){ ++polls; return value; }
} PcConsole;
"""+helpers+"""
int main(){
    for(int n=-1;n<256;++n) {
        PcConsole.value=n;
        assert(readPcMenuByte()==n);
        assert(PcConsole.reads==n+2 && PcConsole.polls==0);
    }
    for(int n=0;n<=64;++n) {
        PcConsole.value=n;
        assert(pcMenuInputReady()==(n!=0));
        assert(PcConsole.reads==257 && PcConsole.polls==n+1);
    }
}
"""
with tempfile.TemporaryDirectory() as path:
    exe=Path(path)/'check'
    sp.run(['g++','-std=gnu++11','-Os','-flto','-Wall','-Werror','-x','c++','-','-o',exe],
           input=code,text=True,check=True)
    sp.run([exe],timeout=5,check=True)
print('PASS 34 menu sites, 257 signed results, 65 availability counts')
