"""Isolate PC text, MSX range representation and SFM operations without touching Config.h."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='5aae979ec0f4c8d608bfd8072d5c3299d5d0cccc'
FILES=('Cart_Reader.ino','MSX.ino','NES.ino','PcStorage.cpp','PcStorage.h','SFM.ino')
ROOT=Path(__file__).resolve().parents[2]


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def console_edit(name,data):
    if name=='PcStorage.h':
        mark=b'extern PcSerial PcConsole;'
        extra=b"""
// Console only. Keep the two Flash-string overloads separate from display and log output.
void pcPrintFlash(const __FlashStringHelper* text) __attribute__((noinline, noclone));
void pcPrintlnFlash(const __FlashStringHelper* text) __attribute__((noinline, noclone));
"""
        assert data.count(mark)==1
        return data.replace(mark,mark+b'\r\n'+extra.replace(b'\n',b'\r\n').rstrip())
    lines=data.splitlines(keepends=True)
    count=0
    for i,line in enumerate(lines):
        # Keep the R16 LED block and the standalone SD path test unchanged.
        if name=='Cart_Reader.ino' and i+1 in (4289,4295):
            continue
        if name=='PcStorage.cpp' and i+1==2063:
            continue
        if line.lstrip().startswith(b'//') or (name=='PcStorage.cpp' and i+1<1512) or (name=='NES.ino' and i+1>1870):
            continue
        lines[i],n=re.subn(rb'PcConsole\.print(ln)?\((?=(?:F|FS|SD_SHARED_FLASH)\()',
                           lambda m:b'pcPrint'+(m[1] or b'')+b'Flash(',line)
        count+=n
    assert count=={'Cart_Reader.ino':36,'MSX.ino':50,'NES.ino':38,'PcStorage.cpp':14}[name]
    data=b''.join(lines)
    if name=='PcStorage.cpp':
        mark=b'void pcPrintSdMetric('
        helper=b"""void pcPrintFlash(const __FlashStringHelper* text) {
  PcConsole.print(text);
}
void pcPrintlnFlash(const __FlashStringHelper* text) {
  PcConsole.println(text);
}

"""
        assert data.count(mark)==1
        data=data.replace(mark,helper.replace(b'\n',b'\r\n')+mark)
    return data


@lru_cache(None)
def rewrite(name,data,mode='both'):
    assert mode in ('before','console','sfm','msx','both')
    if name=='SFM.ino':
        return source('HEAD',name) if mode in ('sfm','both') else data
    if mode in ('console','both'):
        data=console_edit(name,data)
    if name=='MSX.ino' and mode in ('msx','both'):
        head=source('HEAD',name)
        start=b'// All ROM windows below'
        old=b'void readSegment_MSX('
        marker=b'//********'
        a,b=data.index(old),head.index(start)
        data=data[:a]+head[b:head.index(marker,b)]+data[data.index(marker,a):]
    return data


if __name__=='__main__':
    base=sys.argv[1] if len(sys.argv)>1 else BASE
    for name in FILES:
        original=source(base,name)
        assert rewrite(name,original)==source('HEAD',name),name
        assert rewrite(name,original,'before')==original
    changes=sp.check_output(['git','diff','--name-only',base,'HEAD','--','Cart_Reader/',':!Cart_Reader/data/'],cwd=ROOT,text=True)
    assert set(changes.splitlines())=={'Cart_Reader/'+f for f in FILES}
    print('R23 edits reconstructed. 138 PC output calls. Config.h unchanged.')
