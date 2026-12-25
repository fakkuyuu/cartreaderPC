"""Reproduce the four R27 changes from R26 independently and together."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='a67cd37176213168bbaca793125ac808d5474ea5'
ROOT=Path(__file__).resolve().parents[2]
SKETCH='Cart_Reader.ino'
FILES=('PcStorage.h','PcStorage.cpp')+tuple(x+'.ino' for x in
        'Cart_Reader GB GBA GBM GBS MD MSX N64 NES PCE SFM SNES SV VBOY'.split())
GROUPS=('console','menu','counts','folders')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


def once(s,old,new):
    assert s.count(old)==1,old[:100]
    return s.replace(old,new)


DECL="""
// PC text output only. A character and an unsigned decimal use different overloads.
void pcMenuChar(char value) __attribute__((noinline, noclone));
void pcMenuRamLine(const char* text) __attribute__((noinline, noclone));
"""
TEXT="""void pcMenuChar(char value) {
  PcConsole.print(value);
}
void pcMenuRamLine(const char* text) {
  PcConsole.println(text);
}

"""
COUNTS="""// Reset the caller's entire 32-bit counter, including its high bytes.
#if defined(ENABLE_GBX) || defined(ENABLE_N64) || (defined(ENABLE_MD) && defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) resetVerifyCount(unsigned long& count) {
#else
static inline __attribute__((always_inline)) void resetVerifyCount(unsigned long& count) {
#endif
  count = 0;
}

"""
FOLDERS="""// The save directory search wraps at 32767. Keep the ordinary dump
// increment separate, and only persist the value at the original commit points.
static void __attribute__((noinline,noclone)) storeDumpFolderNumber(const int& number) {
  EEPROM_writeAnything(0, number);
}

#if defined(ENABLE_NES) && (defined(ENABLE_GBX) || defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) nextSaveFolderNumber(int& number) {
#else
static inline __attribute__((always_inline)) void nextSaveFolderNumber(int& number) {
#endif
  number = (number == 32767) ? 0 : number + 1;
}

"""
NP="""// Game Boy Memory and SF Memory share the NP directory. Preserve extension
// case, the order of both directory operations, and the EEPROM update.
static void __attribute__((noinline,noclone)) prepareNpDump(const char* fmt, const char* extension) {
  loadDumpFolderNumber();
  formatNumberedName(fmt, foldern);
  strcat(fileName, extension);
  sd.mkdir("NP", true);
  sd.chdir("NP");
  advanceDumpFolderNumber();
}

"""
DISPLAY="""// Keep decimal menu values separate from literal characters and HEX indices.
static void __attribute__((noinline,noclone)) pcMenuNumber(uint16_t number) {
  PcConsole.print(number);
}

"""


def console(name,s):
    if name=='PcStorage.h':
        anchor='// Cold diagnostic text shared across the sketch and PcStorage.cpp.'
        return once(s,anchor,DECL.lstrip()+'\n'+anchor)
    if name not in (SKETCH,'PcStorage.cpp','MSX.ino','NES.ino'):
        return s
    for value in (r"'\t'","'='","entry.isDir()?'D':'F'"):
        s=s.replace('PcConsole.print('+value+');','pcMenuChar('+value+');')
    for text in ['browserToken','answers[i]','databaseName']:
        s=s.replace('PcConsole.println('+text+');','pcMenuRamLine('+text+');')
    if name=='PcStorage.cpp':
        anchor='static uint8_t* sharedFileCache = nullptr;'
        s=once(s,anchor,TEXT+anchor)
        s=once(s,'PcConsole.print(status);','pcPrintFlash(status);')
        s=once(s,'PcConsole.println(message);','pcPrintlnFlash(message);')
        s=once(s,'pcPrintFlash(F("[SD] chdir failed path=")); PcConsole.println(absolute);',
                 'pcPrintFlash(F("[SD] chdir failed path=")); pcMenuRamLine(absolute);')
    if name==SKETCH:
        s=once(s,'PcConsole.println(question);','pcPrintlnFlash(question);')
        for prefix in ('print','println'):
            a=s.index('void '+prefix+'_Msg(const __FlashStringHelper* string) {')
            b=s.index('\n}',a)
            section=once(s[a:b],'PcConsole.'+prefix+'(string);',
                         ('pcPrintFlash' if prefix=='print' else 'pcPrintlnFlash')+'(string);')
            s=s[:a]+section+s[b:]
        s=once(s,'PcConsole.println(myString);','pcMenuRamLine(myString);')
    if name=='MSX.ino':
        s=once(s,'PcConsole.print(code);','pcMenuChar(code);')
        s=once(s,'PcConsole.print(title);','pcPrintFlash(title);')
    return s


def menu(name,s):
    if name==SKETCH:
        anchor='// Count the modules that share path setup and numeric display code.'
        return once(s,anchor,DISPLAY+anchor)
    if name not in ('MSX.ino','NES.ino'):
        return s
    if name=='NES.ino':
        # The decimal index is a byte. Leave signed serial input and HEX alone.
        s=once(s,"  PcConsole.print(i);\n  "+("pcMenuChar" if 'pcMenuChar' in s else 'PcConsole.print')+"('=');",
               "  pcMenuNumber(i);\n  "+("pcMenuChar" if 'pcMenuChar' in s else 'PcConsole.print')+"('=');")
        for value in ('newmapper','(pgm_read_word(mapsize + i) & 0x03FFu)','nesRomSizeAt(i, chr)','ramDisplaySizeR70_NES(i)'):
            s=once(s,'PcConsole.print('+value+');','pcMenuNumber('+value+');')
        s=s.replace('PcConsole.print((chr ? F(', 'pcPrintFlash((chr ? F(')
        s=s.replace('PcConsole.print((mapper == 16 || mapper == 159 || mapper == 80 ||', 'pcPrintFlash((mapper == 16 || mapper == 159 || mapper == 80 ||')
    else:
        s=once(s,'PcConsole.print(mapper);','pcMenuNumber(mapper);')
    for old,new in [('println_Msg','printSmallNumberLine'),('print_Msg','printSmallNumber')]:
        s=re.sub(r'\b'+old+r'\(((?:nesRomSizeAt|ramDisplaySizeR70_NES|ramCapacityKiB_MSX)\([^()]*\))\);',new+r'(\1);',s)
    return s


def counts(name,s):
    if name==SKETCH:
        anchor='// Count the modules that share path setup and numeric display code.'
        return once(s,anchor,COUNTS+anchor)
    if name not in ('GB.ino','GBA.ino','MD.ino','N64.ino','SNES.ino','SV.ino','VBOY.ino'):
        return s
    # R26 lines are pinned. Skip local byte/long shadows in the MPK and EEPROM
    # routines and the independently compiled FlashRAM blank-check fixture.
    excluded=(1721,1734,2274,2572) if name=='N64.ino' else ()
    return ''.join(line.replace('writeErrors = 0;', 'resetVerifyCount(writeErrors);')
                   if line.strip()=='writeErrors = 0;' and i not in excluded else line
                   for i,line in enumerate(s.splitlines(True),1))


def folders(name,s):
    if name in (SKETCH,'NES.ino'):
        s=s.replace('foldern = (foldern == 32767) ? 0 : foldern + 1;','nextSaveFolderNumber(foldern);')
        s=s.replace('EEPROM_writeAnything(0, foldern);','storeDumpFolderNumber(foldern);')
        if name=='NES.ino':
            s=once(s,'EEPROM_readAnything(0, foldern);','loadDumpFolderNumber();')
        else:
            anchor='// Count the modules that share path setup and numeric display code.'
            s=once(s,anchor,FOLDERS+anchor)
            anchor='void printAndIncrementFolder(bool displayClear, bool fastSdDisplay) {'
            s=once(s,anchor,NP+anchor)
    if name in ('PCE.ino','GBS.ino'):
        s,n=re.subn(r'foldern = foldern \+ 1;\n +EEPROM_writeAnything\(0, foldern\);',
                    'advanceDumpFolderNumber();',s)
        assert n==1
    if name in ('GBM.ino','SFM.ino'):
        s,n=re.subn(r'loadDumpFolderNumber\(\);\n +formatNumberedName\((PSTR\("(?:GBM|SFM)%d"\)), foldern\);\n +strcat\(fileName, ("\.\w+")\);\n +sd.mkdir\("NP", true\);\n +sd.chdir\("NP"\);\n +// write new folder number back to eeprom\n +advanceDumpFolderNumber\(\);',
                    r'prepareNpDump(\1, \2);',s)
        assert n==(2 if name=='GBM.ino' else 1),name
    return s


def rewrite(name,data,mode='both'):
    if mode=='before':
        return data
    assert mode in GROUPS+('both',)
    s=data.decode().replace('\r\n','\n')
    for fn in (counts,console,menu,folders):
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
    print('R27 edits reconstructed, including all primary variants.')
