"""Recreate each R22 edit in a disposable sketch, or audit the source diff."""
from pathlib import Path
import subprocess as sp
import sys

BASE='b03ddce48c1b41924f40e32a77185c1e1ee2c379'
FILES=('Cart_Reader.ino','PcStorage.h')
ROOT=Path(__file__).resolve().parents[2]


def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def rewrite(name,data,mode='both'):
    assert mode in ('before','init','options','both')
    if name=='PcStorage.h' and mode in ('init','both'):
        old=b'  HybridFsFile() = default;'
        new=b"""#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__)
  // Share the construction code. Each handle still owns its two file objects.
  HybridFsFile() __attribute__((noinline, noclone)) {}
#else
  HybridFsFile() = default;
#endif"""
    elif name=='Cart_Reader.ino' and mode in ('options','both'):
        old=b'#include "AutoOptimize.h"'
        new=old+b'\n#include "CompactLoops.h"'
    else:
        return data
    assert data.count(old)==1
    return data.replace(old,new.replace(b'\n',b'\r\n' if b'\r\n' in data else b'\n'))


if __name__=='__main__':
    base=sys.argv[1] if len(sys.argv)>1 else BASE
    for name in FILES:
        old=source(base,name)
        assert rewrite(name,old)==source('HEAD',name)
        assert rewrite(name,old,'before')==old
        assert {rewrite(name,old,m) for m in ('init','options')}=={old,rewrite(name,old)}
    changes=sp.check_output(['git','diff','--name-only',base,'HEAD','--','Cart_Reader/',':!Cart_Reader/data/'],cwd=ROOT,text=True)
    assert set(changes.splitlines())=={'Cart_Reader/'+f for f in (*FILES,'CompactLoops.h')}
    print('R22 edits reconstructed. Config.h, R18 policy and transfer code unchanged.')
