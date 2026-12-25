"""Reconstruct the four R26 trials independently or together from R25."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='1721fa16a03618c806abaa730ae93f0a4cc65cdb'
ROOT=Path(__file__).resolve().parents[2]
SKETCH='Cart_Reader.ino'
FILES=tuple(x+'.ino' for x in 'Cart_Reader GB GBM GBS GBA WS SFM PCE MSX N64 NES SNES NGP MD SMS VBOY'.split())
GROUPS=('menu','paths','numbers','report')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


MENU="""// Share only the coordinates. Keep drawing order and refresh timing at the caller.
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
static void __attribute__((noinline,noclone)) advanceDisplayRow() {
  display.setCursor(0, display.ty + 8);
}

static void __attribute__((noinline,noclone)) drawMenuCursor(int row, bool header) {
  display.drawBox(1, header ? 3 : 8 * row + 11, 3, 3);
}
#endif

"""
START="""// Keep short wrappers inline in sparse builds.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_MD) + defined(ENABLE_SNES) + defined(ENABLE_NES)) >= 3
#define PC136_UI_FN __attribute__((noinline, noclone))
#else
#define PC136_UI_FN inline __attribute__((always_inline))
#endif
"""
PATHS="""// Pass fixed argument lists to the existing formatter, retaining its length result.
static PC136_UI_FN int formatNumberedName(const char* fmt, int number) {
  return formatText_P(fileName, sizeof(fileName), fmt, number);
}

static PC136_UI_FN int formatRomFolder(const char* fmt, int number) {
  return formatText_P(folder, sizeof(folder), fmt, romName, number);
}

static PC136_UI_FN int formatTextPair(char* out, size_t capacity, const char* fmt, const char* a, const char* b) {
  return formatText_P(out, capacity, fmt, a, b);
}

static PC136_UI_FN bool openNamedFileForRead() {
  return myFile.open(fileName, O_READ);
}

static PC136_UI_FN void enterDumpFolder() {
  sd.mkdir(folder, true);
  sd.chdir(folder);
}
"""
NUMBERS="""// Decimal output only. Widen unsigned byte/word arguments once inside each helper.
void print_Msg(unsigned long message);
void println_Msg(unsigned long message);
static PC136_UI_FN void printSmallNumber(uint16_t value) {
  print_Msg(static_cast<unsigned long>(value));
}

static PC136_UI_FN void printSmallNumberLine(uint16_t value) {
  println_Msg(static_cast<unsigned long>(value));
}

static PC136_UI_FN void printRomMegabits(uint32_t bytes) {
  print_Msg(bytes * 8 / 1024 / 1024);
}

static PC136_UI_FN void printKibibytes(uint32_t bytes) {
  print_Msg(bytes / 1024);
}

static PC136_UI_FN void printMebibytes(uint32_t bytes) {
  print_Msg(bytes / 1048576);
}
"""


def menu(s):
    # Keep the early verification display independent. Defining the helpers
    # immediately after display moved sdBuffer in the linked AVR image.
    split=s.index('// Refresh only the reader')
    first,s=s[:split],s[split:]
    for old,new,count in [
            ('display.setCursor(0, display.ty + 8);','advanceDisplayRow();',9),
            ('display.drawBox(1, 8 * choice + 11, 3, 3);','drawMenuCursor(choice, false);',3),
            ('display.drawBox(1, bootHeaderSelected ? 3 : 8*choice+11, 3, 3);','drawMenuCursor(choice, bootHeaderSelected);',2)]:
        assert s.count(old)==count
        s=s.replace(old,new)
    anchor='static void progressbarMessage('
    assert s.count(anchor)==1
    return first+s.replace(anchor,MENU+anchor)


def paths(s):
    s=re.sub(r'formatText_P\(fileName, sizeof\(fileName\), (PSTR\("[^"]*%d[^"]*"\)), (foldern|bank_index \+ 1)\)',
             r'formatNumberedName(\1, \2)',s)
    # The R23 mapping test compiles readMapping in isolation.
    s=s.replace('formatNumberedName(PSTR("NP%d"), foldern);',
                'formatText_P(fileName, sizeof(fileName), PSTR("NP%d"), foldern);')
    s=re.sub(r'formatText_P\(folder, sizeof\(folder\),\s+(PSTR\("(?:GB|WS)/ROM/%s/%d"\)|gbaRomFolderFormat), romName, (foldern(?: - 1)?)\)',
             r'formatRomFolder(\1, \2)',s)
    s=re.sub(r'formatText_P(?=\((?:fileName|filePath|key|pcQuery|outPathBuf), [^,\n]+, PSTR\("(?:%s/%s|%s\.%s|,?%s,%s,?)"\))','formatTextPair',s)
    s=s.replace('myFile.open(fileName, O_READ)','openNamedFileForRead()')
    return re.sub(r'^([ ]*)sd.mkdir\(folder, true\);\n\1sd.chdir\(folder\);',r'\1enterDumpFolder();',s,flags=re.M)


def numbers(name,s):
    small={'Cart_Reader':'romVersion flashid','GB':'romBanks','MD':'currChip',
           'SNES':'romSpeed romSize numBanks romSize2 numBanks2','SFM':'romVersion romSize numBanks',
           'NES':'mapper newmapper','MSX':'msxmapper msxmapselect newmsxmapper'}
    for arg in small.get(name[:-4],'').split():
        # Leave the programming menu (also built independently by the R11 trace) intact.
        if arg=='mapper':
            s=s.replace('\n  println_Msg(mapper);','\n  printSmallNumberLine(mapper);')
            continue
        for old,new in [('print_Msg','printSmallNumber'),('println_Msg','printSmallNumberLine')]:
            s=re.sub(r'^([ ]*)'+old+r'\('+arg+r'\);',r'\1'+new+'('+arg+');',s,flags=re.M)
    if name=='MD.ino':
        # Keep the R10 CFI identification fixture self-contained.
        a=s.index('bool identifyFlashCFIChip_MD(byte currChip) {')
        b=s.index('\n}',a)
        s=s[:a]+s[a:b].replace('printSmallNumber(currChip);','print_Msg(currChip);')+s[b:]
    if name in ('MD.ino','VBOY.ino'):
        s=re.sub(r'print_Msg\((cartSize(?:Lockon|Sonic2)?) \* 8 / 1024 / 1024\);',r'printRomMegabits(\1);',s)
    if name in ('N64.ino','SMS.ino','VBOY.ino'):
        s=re.sub(r'print_Msg\((cartSize|fileSize) / 1024\);',r'printKibibytes(\1);',s)
    if name in ('N64.ino','GBA.ino'):
        s=re.sub(r'print_Msg\((cartSize|fileSize) / (?:1048576|0x100000)\);',r'printMebibytes(\1);',s)
    return s


def rewrite(name,data,mode='both'):
    if mode=='before':
        return data
    assert mode in GROUPS+('both',)
    groups=GROUPS if mode=='both' else (mode,)
    s=data.decode().replace('\r\n','\n')
    if 'menu' in groups and name==SKETCH:
        s=menu(s)
    if 'paths' in groups:
        s=paths(s)
    if 'numbers' in groups:
        s=numbers(name,s)
    if name==SKETCH:
        if 'report' in groups:
            start=s.index('#if defined(ENABLE_NES) && (defined(ENABLE_GBX) || defined(ENABLE_SNES))',s.index('void writeDumpField('))
            end=s.index('void writeDumpSizeLine(',start)
            tail=s[end:].replace('#undef PC136_REPORT_FN\n','',1)
            s=s[:start]+'// Both callers can reuse their live file and formatting registers.\nstatic inline __attribute__((always_inline)) '+tail
        extra=[code for group,code in [('paths',PATHS),('numbers',NUMBERS)] if group in groups]
        if extra:
            anchor='// Keep the file object'
            assert s.count(anchor)==1
            s=s.replace(anchor,START+'\n'.join(extra)+'#undef PC136_UI_FN\n\n'+anchor)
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
    print('R26 edits reconstructed, including all primary variants.')
