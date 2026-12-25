"""Rebuild each R28 experiment from the published R27 source."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='93d7edaba0b3a6327c5cd23ea55d1b39da60f0c4'
ROOT=Path(__file__).resolve().parents[2]
SKETCH='Cart_Reader.ino'
FILES=('PcStorage.cpp',)+tuple(x+'.ino' for x in
       'Cart_Reader ZZ_StandaloneAuto GB GBM GBS GBA MD NES N64 SNES SFM WS NGP'.split())
GROUPS=('reports','database','hextext','positions','identity')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def once(s,old,new):
    assert s.count(old)==1,old
    return s.replace(old,new)


def insert(s,code):
    marker='void rewind_line(FsFile& readfile, byte count = 1, uint32_t floor = 0) {'
    return once(s,marker,code+marker)


LOG="""// The text report belongs to myFile. Keep its Flash-string overload and CRLF.
#if defined(ENABLE_NGP) && defined(ENABLE_NES)
static void __attribute__((noinline,noclone)) writeReportLine(const __FlashStringHelper* text) {
#else
static inline __attribute__((always_inline)) void writeReportLine(const __FlashStringHelper* text) {
#endif
  myFile.println(text);
}

"""


def reports(name,s):
    if name==SKETCH:
        return insert(s,LOG)
    if name=='ZZ_StandaloneAuto.ino':
        for old,new in [('PcConsole.print(F(', 'pcPrintFlash(F('),
                        ('PcConsole.println(F(', 'pcPrintlnFlash(F('),
                        ('PcConsole.print(sdHostKind()', 'pcPrintFlash(sdHostKind()'),
                        ('PcConsole.println(sdHostKind()', 'pcPrintlnFlash(sdHostKind()'),
                        ('PcConsole.print(ok ?', 'pcPrintFlash(ok ?'),
                        ('PcConsole.println(sdHost.crcTable', 'pcPrintlnFlash(sdHost.crcTable'),
                        (r"PcConsole.print('\t')",r"pcMenuChar('\t')")]:
            assert old in s
            s=s.replace(old,new)
    if name=='PcStorage.cpp':
        s=once(s,'PcConsole.print(F("[SD] mkdir failed path="));','pcPrintFlash(F("[SD] mkdir failed path="));')
        s=once(s,'PcConsole.println(absolute);','pcMenuRamLine(absolute);')
        s=s.replace('PcConsole.print(label);','pcPrintFlash(label);')
    if name in ('NES.ino','NGP.ino'):
        s=s.replace('myFile.println(F(', 'writeReportLine(F(').replace('myFile.println(FS(', 'writeReportLine(FS(')
    return s


DB="""// Only use these for the current file. Other handles (including database
// selection dialogs) must continue to use their own file and position.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_SNES)) >= 2
#define PC136_DB_FN __attribute__((noinline,noclone))
#else
#define PC136_DB_FN inline __attribute__((always_inline))
#endif
static PC136_DB_FN int availableInCurrentFile() {
  return myFile.available();
}

static PC136_DB_FN void skipCurrentDbLine() {
  skip_line(&myFile);
}

static PC136_DB_FN void readCurrentDbLine(char* dest, uint8_t capacity) {
  get_line(dest, &myFile, capacity);
}
#undef PC136_DB_FN

"""


def database(name,s):
    if name not in (SKETCH,'GBA.ino','N64.ino','SNES.ino'):
        return s
    s=s.replace('while (myFile.available())','while (availableInCurrentFile())')
    s=s.replace('skip_line(&myFile);','skipCurrentDbLine();')
    s=re.sub(r'get_line\((\w+), &myFile, ',r'readCurrentDbLine(\1, ',s)
    if name==SKETCH:
        s=insert(s,DB)
    return s


HEX="""// Only the low two or four hexadecimal digits are requested at these sites.
// Keep the same uppercase formatter, leading zeroes and terminating NUL.
#if defined(ENABLE_GBX) && (defined(ENABLE_WS) || defined(ENABLE_NGP) || defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) formatByteHex(char* dest, uint8_t value) {
#else
static inline __attribute__((always_inline)) void formatByteHex(char* dest, uint8_t value) {
#endif
  formatFixedHex(dest, value, 2);
}

#if (defined(ENABLE_GBX) + defined(ENABLE_SNES) + defined(ENABLE_WS) + defined(ENABLE_MD)) >= 2
static void __attribute__((noinline,noclone)) formatWordHex(char* dest, uint16_t value) {
#else
static inline __attribute__((always_inline)) void formatWordHex(char* dest, uint16_t value) {
#endif
  formatFixedHex(dest, value, 4);
}

"""


def hextext(name,s):
    if name not in (SKETCH,'GB.ino','GBM.ino','GBS.ino','GBA.ino','MD.ino','NGP.ino','SNES.ino','WS.ino'):
        return s
    for width,fn in ((2,'formatByteHex'),(4,'formatWordHex')):
        s=re.sub(r'formatFixedHex\(([^;\n]+), '+str(width)+r'\);',fn+r'(\1);',s)
    if name==SKETCH:
        s=insert(s,HEX)
    return s


POS="""// Leave the original zero-offset decisions with each caller. In particular,
// SFM verification always seeks, and readFLASH_GBA uses an absolute offset.
#if defined(ENABLE_GBX) && defined(ENABLE_SFM)
static void __attribute__((noinline,noclone)) seekCurrentRelative(int32_t offset) {
#else
static inline __attribute__((always_inline)) void seekCurrentRelative(int32_t offset) {
#endif
  myFile.seekCur(offset);
}

#if defined(ENABLE_GBX) && defined(ENABLE_SNES) && defined(ENABLE_NES)
static uint32_t __attribute__((noinline,noclone)) currentFilePosition() {
#else
static inline __attribute__((always_inline)) uint32_t currentFilePosition() {
#endif
  return myFile.curPosition();
}

"""


def positions(name,s):
    if name in ('GBA.ino','SFM.ino'):
        s=s.replace('myFile.seekCur(pos);','seekCurrentRelative(pos);')
    if name in ('GBA.ino','SNES.ino','NES.ino'):
        s=s.replace('myFile.curPosition()','currentFilePosition()')
    if name==SKETCH:
        s=s.replace('myFile.seekCur(-36);','seekCurrentRelative(-36);')
        s=s.replace('myFile.seekCur(4);','seekCurrentRelative(4);')
        s=insert(s,POS)
    return s


ID="""// Match the complete secondary ID, including the terminator. cartID can
// change while probing the second chip, so read it at each decision.
static bool __attribute__((noinline,noclone)) matchesReproId_N64(const char* id) {
  return strcmp(cartID, id) == 0;
}

"""


def identity(name,s):
    if name!='N64.ino':
        return s
    a=s.index('void idFlashrom_N64() {')
    b=s.index('// Share buffered AMD writes;',a)
    block,n=re.subn(r'strcmp\(cartID, "([0-9A-F]{4})"\) == 0',r'matchesReproId_N64("\1")',s[a:b])
    assert n==9,n
    return s[:a]+ID+block+s[b:]


def rewrite(name,data,mode='both'):
    if mode=='before':
        return data
    assert mode in GROUPS+('both',)
    s=data.decode().replace('\r\n','\n')
    for fn in (reports,database,hextext,positions,identity):
        if mode in ('both',fn.__name__):
            s=fn(name,s)
    if b'\r\n' in data:
        s=s.replace('\n','\r\n')
    return s.encode()


if __name__=='__main__':
    base=sys.argv[1] if len(sys.argv)>1 else BASE
    for name in FILES:
        old=source(base,name)
        new=rewrite(name,old)
        assert old!=new,name
        if '--write' in sys.argv:
            (ROOT/'Cart_Reader'/name).write_bytes(new)
        else:
            assert new==source('HEAD',name),name
    if '--write' not in sys.argv:
        diff=sp.check_output(['git','diff','--name-only',base,'HEAD','--','Cart_Reader/',':!Cart_Reader/data/'],cwd=ROOT,text=True)
        assert set(diff.splitlines())=={'Cart_Reader/'+n for n in FILES}
    print('R28 edits reconstructed from R27.')
