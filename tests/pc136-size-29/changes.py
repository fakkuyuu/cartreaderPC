"""Reconstruct R29 as separate changes or a single linked sketch from R28."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='67b8cce1dc7e53b3881619c8b7b15515ffada1a2'
ROOT=Path(__file__).resolve().parents[2]
SKETCH='Cart_Reader.ino'
FILES=('PcStorage.cpp','PcStorage.h')+tuple(x+'.ino' for x in
       'Cart_Reader ZZ_StandaloneAuto GB GBA MD N64 SNES SFM SMS SV VBOY FLASH'.split())
GROUPS=('counts','console','metrics','spaces')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)


COUNT="""// Only a mismatch calls this path. Keep the full unsigned counter and
// leave the local MPK header and EEPROM counters in their own routines.
#if defined(ENABLE_GBX) || defined(ENABLE_N64) || (defined(ENABLE_MD) && defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) countVerifyMismatch(unsigned long& count) {
#else
static inline __attribute__((always_inline)) void countVerifyMismatch(unsigned long& count) {
#endif
  ++count;
}

"""


def counts(name,s):
    if name==SKETCH:
        anchor="// Reset the caller's entire 32-bit counter"
        return once(s,anchor,COUNT+anchor)
    if name not in ('GB.ino','GBA.ino','MD.ino','N64.ino','SNES.ino','SV.ino','VBOY.ino'):
        return s
    # Only the global writeErrors, never N64's two local shadows.
    return ''.join(re.sub(r'(?:\+\+writeErrors|writeErrors\+\+);','countVerifyMismatch(writeErrors);',line)
                   if name!='N64.ino' or i not in (1725,1748,2286) else line
                   for i,line in enumerate(s.splitlines(True),1))


def console(name,s):
    if name!=SKETCH:
        return s
    for old,new in [('PcConsole.println(mode);','pcPrintlnFlash(mode);'),
                    ('PcConsole.print(F("[LED]', 'pcPrintFlash(F("[LED]'),
                    ('PcConsole.println((const __FlashStringHelper*)(ledLabels', 'pcPrintlnFlash((const __FlashStringHelper*)(ledLabels'),
                    ('PcConsole.println(F("unknown"));','pcPrintlnFlash(F("unknown"));')]:
        s=once(s,old,new)
    return s


def metrics(name,s):
    if name=='PcStorage.h':
        a='void pcPrintSdMetric('
        return once(s,a,'''void pcPrintSdValue(uint32_t value) __attribute__((noinline, noclone));
void pcPrintSdValueLine(uint32_t value) __attribute__((noinline, noclone));
'''+a)
    if name=='PcStorage.cpp':
        a='void pcPrintSdMetric('
        start=s.index(a)
        end=s.index('void pcMenuChar(',start)
        s=s[:start]+'''void pcPrintSdValue(uint32_t value) {
  PcConsole.print(value);
}
void pcPrintSdValueLine(uint32_t value) {
  PcConsole.println(value);
}

'''+s[start:end].replace('PcConsole.print(value);','pcPrintSdValue(value);').replace('PcConsole.println(value);','pcPrintSdValueLine(value);')+s[end:]
        s=once(s,'PcConsole.println(total);','pcPrintSdValueLine(total);')
        s=once(s,'PcConsole.println(entry.isDir()?', 'pcPrintSdValueLine(entry.isDir()?')
    if name=='ZZ_StandaloneAuto.ino':
        s=s.replace('PcConsole.print(sdHost.', 'pcPrintSdValue(sdHost.')
        s=s.replace('PcConsole.println(sdHost.', 'pcPrintSdValueLine(sdHost.')
    return s


SPACE="""// This line has a single space, unlike printBlankLine(). Preserve the
// display and log handling of the original Flash-string overload.
#if (defined(ENABLE_MD) + defined(ENABLE_SMS) + defined(ENABLE_N64) + defined(ENABLE_SNES) + defined(ENABLE_VBOY)) >= 2
static void __attribute__((noinline,noclone)) printSpaceLine() {
#else
static inline __attribute__((always_inline)) void printSpaceLine() {
#endif
  println_Msg(FS(FSTRING_SPACE));
}

"""


def spaces(name,s):
    if name==SKETCH:
        a='void printBlankLine() {'
        return once(s,a,SPACE+a)
    return s.replace('println_Msg(FS(FSTRING_SPACE));','printSpaceLine();')


def rewrite(name,data,mode='both'):
    if mode=='before':
        return data
    assert mode in GROUPS+('both',)
    s=data.decode().replace('\r\n','\n')
    for fn in (counts,console,metrics,spaces):
        if mode in ('both',fn.__name__):
            s=fn(name,s)
    if b'\r\n' in data:
        s=s.replace('\n','\r\n')
    return s.encode()


if __name__=='__main__':
    for name in FILES:
        old=source(BASE,name)
        new=rewrite(name,old)
        assert old!=new,name
        if '--write' in sys.argv:
            (ROOT/'Cart_Reader'/name).write_bytes(new)
        else:
            assert new==source('HEAD',name),name
    if '--write' not in sys.argv:
        diff=sp.check_output(['git','diff','--name-only',BASE,'HEAD','--','Cart_Reader/',':!Cart_Reader/data/'],cwd=ROOT,text=True)
        assert set(diff.splitlines())=={'Cart_Reader/'+n for n in FILES}
    print('R29 edits reconstructed from R28.')
