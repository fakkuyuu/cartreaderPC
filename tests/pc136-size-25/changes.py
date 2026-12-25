"""Recreate each of the four R25 experiments from the R24 tree."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE='2fc1d8b44cf349b7952904f33193919ab41ffefa'
ROOT=Path(__file__).resolve().parents[2]
SKETCH='Cart_Reader.ino'
STORAGE='GB GBA N64 NES MD SNES PCE SMS SV VBOY WS'.split()
FILES=(SKETCH,'PcStorage.cpp','PcStorage.h','NGP.ino')+tuple(x+'.ino' for x in STORAGE)
GROUPS=('storage','wait','fram','report')


@lru_cache(None)
def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],cwd=ROOT)


STORAGE_HELPERS="""
// Keep the file object and buffer address at one call site in larger builds.
// Always query the open handle. A short read, EOF or partial write is observable.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_MD) + defined(ENABLE_SNES) + defined(ENABLE_NES)) >= 2
#define PC136_FILE_FN __attribute__((noinline, noclone))
#else
#define PC136_FILE_FN inline __attribute__((always_inline))
#endif
static PC136_FILE_FN int readCurrentFileByte() {
  return myFile.read();
}

static PC136_FILE_FN uint32_t currentFileLength() {
  return myFile.fileSize();
}

static PC136_FILE_FN int readIntoSdBuffer(size_t count) {
  return myFile.read(sdBuffer, count);
}

static PC136_FILE_FN size_t writeFromSdBuffer(size_t count) {
  return myFile.write(sdBuffer, count);
}
#undef PC136_FILE_FN
"""

REPORT_HELPERS="""
// Preserve Print overloads and order. Keep single-caller log writes inline
// when neither a second save log nor a multi-field report is compiled.
#if defined(ENABLE_NES) || defined(ENABLE_NGP) || (defined(ENABLE_N64) && defined(OPTION_N64_SAVESUMMARY))
#define PC136_REPORT_FN __attribute__((noinline, noclone))
#else
#define PC136_REPORT_FN inline __attribute__((always_inline))
#endif
static PC136_REPORT_FN void writeDumpField(const __FlashStringHelper* label, const char* value) {
  myFile.print(label);
  myFile.println(value);
}
#undef PC136_REPORT_FN

#if defined(ENABLE_NES) && (defined(ENABLE_GBX) || defined(ENABLE_SNES))
#define PC136_REPORT_FN __attribute__((noinline, noclone))
#else
#define PC136_REPORT_FN inline __attribute__((always_inline))
#endif
static PC136_REPORT_FN void writeDumpSizeLine(uint32_t bytes) {
  myFile.print(FS(SharedFlashText::textSaveSizeLabel));
  myFile.print(bytes);
  myFile.println(FS(SharedFlashText::textBytes));
}
#undef PC136_REPORT_FN
"""

WAIT_HELPER="""
// Only for constant waits of at most 255 ms. Arduino still performs the wait.
void shortDelayMs(uint8_t ms) {
  delay(ms);
}
"""

FRAM_HELPERS="""// The second command byte is always zero. Send the same two words in order.
static void __attribute__((noinline, noclone)) sendFramWords_N64(byte op, word arg) {
  setAddress_N64(0x08010000);
  writeWord_N64(word(op) << 8);
  writeWord_N64(arg);
  PORTC |= (1 << 1);
}

static void __attribute__((noinline, noclone)) sendFramOp_N64(byte op) {
  sendFramWords_N64(op, 0);
}

static void __attribute__((noinline, noclone)) sendFramAndWait_N64(byte op) {
  sendFramOp_N64(op);
  fixedDelayMs<10>();
}

byte waitForFram(byte flashramType);
static void __attribute__((noinline, noclone)) executeFram_N64(byte type) {
  sendFramOp_N64(0xD2);
  while (waitForFram(type)) {
    delay(1);
  }
}

"""


def fram(s):
    start=s.index('// Send a command to the flashram command register')
    s=s[:start]+FRAM_HELPERS+s[s.index('// Init fram\nvoid initFram()',start):]
    s,n=re.subn(r'sendFramCmd\(0xD2000000\);\n +while \(waitForFram\(flashramType\)\) \{\n +delay\(1\);\n +\}', 'executeFram_N64(flashramType);',s)
    assert n==2
    s,n=re.subn(r'sendFramCmd\((0x[0-9A-F]{2})000000\);\n +fixedDelayMs<10>\(\);',r'sendFramAndWait_N64(\1);',s)
    assert n==5
    s=re.sub(r'sendFramCmd\((0x[0-9A-F]{2})000000\);',r'sendFramOp_N64(\1);',s)
    s=s.replace('sendFramCmd((0xA5000000 | (((bank * 128) + offset) & 0xFFFF)));',
                'sendFramWords_N64(0xA5, word(bank) * 128 + offset);')
    s=s.replace('for (unsigned long bank = 0x4B00007F; bank < 0x4B00047F; bank += 0x80) {\n      sendFramCmd(bank);',
                'for (word endPage = 0x007F; endPage < 0x047F; endPage += 0x80) {\n      sendFramWords_N64(0x4B, endPage);')
    assert 'sendFramCmd(' not in s
    return s


def storage(name,s):
    lines=[]
    for line in s.splitlines(keepends=True):
        code=line.partition('//')[0]
        if name=='MD.ino' and 'myFile.fileSize()' in code:
            pass  # R6 and R9 have independent command-sequence fixtures.
        elif name=='NES.ino' and 'int bytesRead = myFile.read(sdBuffer, sizeof(sdBuffer));' in code:
            pass  # Leave the independently compiled A29040 programmer intact.
        elif name=='N64.ino' and 'sprintf(' in code:
            pass  # Disabled historical searchCRC example.
        else:
            for old,new in [('myFile.read()', 'readCurrentFileByte()'),
                            ('myFile.fileSize()', 'currentFileLength()'),
                            ('myFile.read(sdBuffer, ', 'readIntoSdBuffer('),
                            ('myFile.write(sdBuffer, ', 'writeFromSdBuffer(')]:
                if old in code:
                    line=line.replace(old,new)
        lines.append(line)
    return ''.join(lines)


def report(name,s):
    if name=='NGP.ino':
        s=s[:s.index('static void printReportLabelLine_NGP(')]+s[s.index('void scanChip_NGP() {'):]
        s=s.replace('printReportLabelLine_NGP(', 'writeDumpField(')
    if name in (SKETCH,'NES.ino'):
        s=re.sub(r'myFile\.print\(FS\(SharedFlashText::textSaveSizeLabel\)\);\n +myFile\.print\((saveSize|size)\);\n +myFile\.println\(FS\(SharedFlashText::textBytes\)\);',r'writeDumpSizeLine(\1);',s)
    for label,value in [('FS(SharedFlashText::textSaveCRC32)','crcText'),('label','buf'),
                        ('FS(SharedFlashText::textGame)','*dbSaveTitle ? dbSaveTitle : "Unknown"'),
                        ('F("Name\\t: ")','romName'),('F("ID\\t: ")','cartID'),('F("Saved To: ")','folder')]:
        s=re.sub(re.escape('myFile.print('+label+');')+r'\n +'+re.escape('myFile.println('+value+');'),
                 lambda _:'writeDumpField('+label+', '+value+');',s)
    return s


def waits(name,s):
    if name=='PcStorage.h':
        return s.replace('extern PcSerial PcConsole;', 'extern PcSerial PcConsole;\nvoid shortDelayMs(uint8_t ms) __attribute__((noinline, noclone));')
    # Keep 2M handoffs, mapper code and repro hardware traces unchanged.
    if name=='PcStorage.cpp':
        first=s.index('static bool gbaRetryTransfer(')
        last=s.index('void PcSerial::flush()')
        return s[:first].replace('delay(150);','shortDelayMs(150);')+s[first:last]+WAIT_HELPER.lstrip('\n')+'\n'+waits(SKETCH,s[last:])
    if name=='N64.ino':
        a,b=s.index('  Flashram functions'),s.index('// Get flashram type')
        return s[:a]+s[a:b].replace('delay(1);','shortDelayMs(1);')+s[b:]
    if name=='GB.ino':
        return s.replace('delay(1);','shortDelayMs(1);')  # Keep the CFI reset delay inside the R10 fixture.
    if name==SKETCH:
        return re.sub(r'\bdelay\((1|5|10|20|50|100|150|250)\);',r'shortDelayMs(\1);',s)
    return s


@lru_cache(None)
def rewrite(name,data,mode='both'):
    assert mode in GROUPS+('before','both')
    if mode=='before':
        return data
    groups=GROUPS if mode=='both' else (mode,)
    s=data.decode().replace('\r\n','\n')
    if 'fram' in groups and name=='N64.ino':
        s=fram(s)
    if 'storage' in groups and (name==SKETCH or name[:-4] in STORAGE):
        s=storage(name,s)
    if 'wait' in groups:
        s=waits(name,s)
    if 'report' in groups and name in (SKETCH,'NES.ino','N64.ino','NGP.ino'):
        s=report(name,s)
    if name==SKETCH:
        anchor='byte sdBuffer[512];\n'
        assert s.count(anchor)==1
        extra=(STORAGE_HELPERS if 'storage' in groups else '')+(REPORT_HELPERS if 'report' in groups else '')
        s=s.replace(anchor,anchor+extra)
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
    print('R25 edits reconstructed, including all primary variants.')
