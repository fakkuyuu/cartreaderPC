"""Isolate teardown, EEPROM, menu input and low-bit activity tests in a disposable sketch."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='dad9df7fc16f09b78a4801174198e887aefb0cf5'
ROOT=Path(__file__).resolve().parents[2]
FILES=('Cart_Reader.ino','PcStorage.h','MD.ino','N64.ino','GBA.ino','SNES.ino','PCE.ino')


MENU=b"""// Only menu input. Keep the signed read result (including -1) and poll once per call.
static int __attribute__((noinline,noclone)) readPcMenuByte() {
  return PcConsole.read();
}

static bool __attribute__((noinline,noclone)) pcMenuInputReady() {
  return PcConsole.available() != 0;
}

""".replace(b'\n',b'\r\n')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def indicators(s):
    for v in ('currBuffer','currByte','myAddress'):
        s=s.replace(v+' % 16384 == 0','(uint16_t('+v+') & 0x3FFFu) == 0')
    for v in ('curr','currByte','a','currAddr'):
        s=re.sub(r'\b'+v+' % 4096 == 0','(uint16_t('+v+') & 0x0FFFu) == 0',s)
    s=s.replace('if ((currByte & 0x3FFF) == 0)','if ((uint16_t(currByte) & 0x3FFFu) == 0)')
    s=s.replace('if (!(address & 16383UL)) blinkLED();','if (!(uint16_t(address) & 0x3FFFu)) blinkLED();')
    for v in ('currByte','nextAddress'):
        s=s.replace(f'{v} && !({v} & 0x3FFF)',f'{v} && !(uint16_t({v}) & 0x3FFFu)')
    return s


@lru_cache(None)
def rewrite(name,data,mode='both'):
    assert mode in ('before','cleanup','eeprom','led','console','both')
    if name=='Cart_Reader.ino':
        if mode not in ('console','both'):
            return data
        assert data.count(b'PcConsole.read()')==19 and data.count(b'PcConsole.available()')==15
        data=data.replace(b'PcConsole.read()',b'readPcMenuByte()')
        data=data.replace(b'PcConsole.available() == 0',b'!pcMenuInputReady()')
        data=data.replace(b'PcConsole.available()',b'pcMenuInputReady()')
        anchor=b'// Operation mode\r\nCORES mode'
        assert data.count(anchor)==1
        return data.replace(anchor,MENU+anchor)
    if name=='PcStorage.h':
        return source('HEAD',name) if mode in ('cleanup','both') else data
    if name=='MD.ino' and mode in ('eeprom','both'):
        head=source('HEAD',name)
        a,b=b'// EEPROM COMMANDS',b'void EepromFinish()'
        data=data[:data.index(a)]+head[head.index(a):head.index(b)]+data[data.index(b):]
    if mode in ('led','both'):
        data=indicators(data.decode()).encode()
    return data


if __name__=='__main__':
    base=sys.argv[1] if len(sys.argv)>1 else BASE
    for name in FILES:
        old=source(base,name)
        assert rewrite(name,old)==source('HEAD',name),name
        assert rewrite(name,old,'before')==old
    changes=sp.check_output(['git','diff','--name-only',base,'HEAD','--','Cart_Reader/',':!Cart_Reader/data/'],cwd=ROOT,text=True)
    assert set(changes.splitlines())=={'Cart_Reader/'+f for f in FILES}
    print('R24 edits reconstructed. Config.h unchanged.')
