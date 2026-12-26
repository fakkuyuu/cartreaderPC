"""Reconstruct each R30 change on the exact R29 sketch."""
from functools import lru_cache
from pathlib import Path
import re
import subprocess as sp
import sys

BASE = 'b79be768d50b7aa261668efbd113977c5dc97196'
ROOT = Path(__file__).resolve().parents[2]
SKETCH = 'Cart_Reader.ino'
GROUPS = ('menus', 'storage', 'files', 'probe')
READ = {'MD': 4, 'MSX': 1, 'N64': 3, 'NES': 1, 'SMS': 1, 'VBOY': 2}
MISSING = {'GB': 2, 'GBA': 2, 'PCE': 1, 'SNES': 1, 'SV': 2, 'WS': 5}
OUTPUT = {'GB': (1, 3), 'GBA': (4, 0), 'GBS': (0, 1), 'MSX': (1, 0), 'PCE': (0, 1),
          'SFM': (1, 2), 'SV': (1, 0), 'VBOY': (1, 0), 'WS': (0, 1)}
FILES = (SKETCH, 'SdLogBulk.h', 'CompactLoops.h', 'PcStorage.cpp') + tuple(
    name+'.ino' for name in sorted(set(READ) | set(MISSING) | set(OUTPUT)))


@lru_cache(None)
def source(ref, name):
    return sp.check_output(['git', 'show', ref+':Cart_Reader/'+name], cwd=ROOT)


def once(s, old, new):
    assert s.count(old) == 1, old
    return s.replace(old, new)


MENU_OPTIONS = """
// R30. Local choices measured with the R22 toolchain guard above.
void draw_progressbar(uint32_t,uint32_t,bool,bool) __attribute__((optimize("no-tree-dominator-opts")));

#ifdef ENABLE_GBX
void gbxMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-scev-cprop")));
#if defined(HW3) && !defined(ENABLE_FLASH)
void gbMenu() __attribute__((optimize("no-gcse")));
#else
void gbMenu() __attribute__((optimize("no-tree-scev-cprop")));
#endif
void gbmMenu() __attribute__((optimize("no-tree-loop-optimize")));
void getCartInfo_GB() __attribute__((optimize("no-tree-dominator-opts")));
#if defined(HW5) && !defined(ENABLE_FLASH)
void gbaMenu() __attribute__((optimize("no-tree-loop-optimize")));
#else
void gbaMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts")));
#endif
static void findGbaSaveInfoR83_GBA(char*,char*) __attribute__((optimize("no-move-loop-invariants,no-split-wide-types")));
#ifdef ENABLE_FLASH
void gbSmartGameMenu() __attribute__((optimize("no-tree-loop-optimize")));
void gbSmartFlashMenu() __attribute__((optimize("no-move-loop-invariants,no-gcse")));
void flashRepro_GBA(boolean) __attribute__((optimize("no-move-loop-invariants,no-reorder-blocks")));
#endif
#endif

#ifdef ENABLE_N64
void n64CartMenu() __attribute__((optimize("no-tree-loop-optimize")));
#endif

#ifdef ENABLE_MD
void getCartInfo_MD() __attribute__((optimize("no-reorder-blocks")));
#endif

#ifdef ENABLE_SMS
void smsMenu() __attribute__((optimize("no-split-wide-types")));
#endif

#ifdef ENABLE_NGP
void ngpMenu() __attribute__((optimize("no-split-wide-types")));
static void enterNgpSystemMenuR51() __attribute__((optimize("no-tree-loop-optimize")));
#endif

#ifdef ENABLE_PCE
void pceMenu() __attribute__((optimize("no-gcse")));
#endif

#ifdef ENABLE_WS
static void enterWsSystemMenuR51() __attribute__((optimize("no-reorder-blocks")));
void wsMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-loop-optimize")));
#endif

#ifdef ENABLE_SNES
void setup_Snes() __attribute__((optimize("no-split-wide-types-early")));
static void enterSnesSystemMenuR51() __attribute__((optimize("no-move-loop-invariants,no-gcse")));
void snesMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts")));
#ifdef ENABLE_SFM
void sfmGameMenu() __attribute__((optimize("no-split-wide-types")));
#endif
#endif
"""


def menus(name, s):
    if name == 'CompactLoops.h':
        end = '\n#endif\n'
        assert s.endswith(end)
        return s[:-len(end)] + MENU_OPTIONS + end
    return s


def storage(name, s):
    if name == SKETCH:
        assert s.count('sdLogScanCache = SdLogLastHeader();') == 3
        return s.replace('sdLogScanCache = SdLogLastHeader();', 'sdLogScanCache.reset();')
    if name == 'SdLogBulk.h':
        assert s.count('cache = SdLogLastHeader();') == 3
        s = s.replace('cache = SdLogLastHeader();', 'cache.reset();')
        return once(s, ' public:\n', ''' public:
  // All invalidation paths must also discard any partial prefix or CR.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__)
  // Only cores that call save_log() read the cache. Inline other resets
  // so dead stores and the entire ten-byte cache can be eliminated.
#if defined(ENABLE_GBX) || defined(ENABLE_MD) || defined(ENABLE_N64) || defined(ENABLE_NES) || defined(ENABLE_SMS) || defined(ENABLE_SNES)
  __attribute__((noinline,noclone))
#else
  __attribute__((always_inline))
#endif
#endif
  void reset() { *this = SdLogLastHeader(); }

''')
    if name == 'PcStorage.cpp':
        start = 'bool HybridSdFs::beginPhysical('
        guard = source(BASE, 'CompactLoops.h').decode().splitlines()[2:6]
        assert guard[0].startswith('#if defined(') and guard[-1].endswith(' == 3')
        options = '// R30. Restrict the SD setup and browser options to the measured AVR build.\n'
        options += '\n'.join(guard)+'''
#define PC136_SD_OPT(option) __attribute__((optimize(option)))
#else
#define PC136_SD_OPT(option)
#endif

'''
        s = once(s, start, options+'bool PC136_SD_OPT("no-gcse") HybridSdFs::beginPhysical(')
        for f in ['physicalRootAction(', 'HybridSdFs::browserRequest(']:
            marker = ')) '+f
            s = once(s, marker, ')) PC136_SD_OPT("no-split-wide-types") '+f)
        a = s.index('\n}', s.index('PC136_SD_OPT("no-split-wide-types") HybridSdFs::browserRequest('))
        s = s[:a+2]+'\n#undef PC136_SD_OPT'+s[a+2:]
    return s


INPUT_HELPERS = """// Share only matching failure paths. A fatal SD error resets the reader,
// whereas a missing save returns to the original caller after the message.
static void __attribute__((noinline,noclone)) requireSelectedFileForRead() {
  if (!openSelectedFileForRead()) fatalSdError();
}

static bool __attribute__((noinline,noclone)) openSelectedOrReportMissing() {
  if (openSelectedFileForRead()) return true;
  reportMissingFile();
  return false;
}

"""
OUTPUT_HELPERS = """// Keep the original error message for each kind of output file.
static void __attribute__((noinline,noclone)) requireOutputOrSdError() {
  if (!openNamedOutputFile()) fatalSdError();
}

static void __attribute__((noinline,noclone)) requireOutputOrCreateError() {
  if (!openNamedOutputFile()) fatalCreateFileError();
}

"""


def files(name, s):
    if name == SKETCH:
        a = 'bool openNamedOutputFile() {'
        b = '// This line has a single space'
        return once(once(s, a, INPUT_HELPERS+a), b, OUTPUT_HELPERS+b)
    stem = Path(name).stem
    if stem in READ or stem in MISSING:
        lines = s.splitlines(True)
        fatal = missing = 0
        for i, line in enumerate(lines):
            if line.strip() != 'if (openSelectedFileForRead()) {':
                continue
            # The FlashRAM routines have their own separate fixture.
            if stem == 'N64' and 'Flashram functions' in ''.join(lines[:i]):
                break
            pad = line.split('if')[0]
            j = next(j for j in range(i+1, len(lines)) if lines[j].startswith(pad+'}'))
            if lines[j] != pad+'} else {\n' or lines[j+2] != pad+'}\n':
                continue
            if lines[j+1] == pad+'  fatalSdError();\n':
                # Keep the block scope and the complete success body unchanged.
                lines[i] = pad+'{\n'+pad+'  requireSelectedFileForRead();\n'
                fatal += 1
            elif lines[j+1] == pad+'  reportMissingFile();\n':
                lines[i] = line.replace('openSelectedFileForRead', 'openSelectedOrReportMissing')
                missing += 1
            else:
                continue
            lines[j] = lines[j+1] = ''
        assert (fatal, missing) == (READ.get(stem, 0), MISSING.get(stem, 0)), (name, fatal, missing)
        s = ''.join(lines)
    if stem in OUTPUT:
        for count, error, helper in zip(OUTPUT[stem], ('fatalSdError', 'fatalCreateFileError'),
                                        ('requireOutputOrSdError', 'requireOutputOrCreateError')):
            pat = r'^( +)if \(!openNamedOutputFile\(\)\)(?: \{\n\1  '+error+r'\(\);\n\1\}|\n\1  '+error+r'\(\);)'
            s, n = re.subn(pat, r'\1'+helper+'();', s, flags=re.M)
            assert n == count, (name, error, n)
    return s


def probe(name, s):
    if name != 'N64.ino':
        return s
    a = s.index('void idFlashrom_N64() {')
    b = s.index('  if ((flashid == 0x1240)', a)
    code = s[a:b]
    assert code.count('cartSize = ') == 11 and code.count('resetIntel4400_N64();') == 2
    code = code.replace('cartSize = ', 'sizeMiB = ')
    code = code.replace('  sizeMiB = 0;', '''  // Probe results are 0..64 MiB. The Intel reset walks cartSize in
  // 128 KiB partitions, so publish the current size before both resets.
  byte sizeMiB = 0;''', 1)
    code = code.replace('    resetIntel4400_N64();', '    cartSize = sizeMiB;\n    resetIntel4400_N64();')
    return s[:a]+code+'  cartSize = sizeMiB;\n'+s[b:]


def rewrite(name, data, mode='both'):
    if mode == 'before':
        return data
    assert mode in GROUPS+('both',)
    s = data.decode().replace('\r\n', '\n')
    for fn in (menus, storage, files, probe):
        if mode in ('both', fn.__name__):
            s = fn(name, s)
    if b'\r\n' in data:
        s = s.replace('\n', '\r\n')
    return s.encode()


if __name__ == '__main__':
    edits = {}
    for name in FILES:
        old = source(BASE, name)
        new = rewrite(name, old)
        assert old != new, name
        edits[name] = new
    if '--write' in sys.argv:
        for name, data in edits.items():
            (ROOT/'Cart_Reader'/name).write_bytes(data)
    else:
        for name, data in edits.items():
            assert data == source('HEAD', name), name
        diff = sp.check_output(['git', 'diff', '--name-only', BASE, 'HEAD', '--', 'Cart_Reader/',
                                ':!Cart_Reader/data/'], cwd=ROOT, text=True)
        assert set(diff.splitlines()) == {'Cart_Reader/'+n for n in FILES}
    print('R30 edits reconstructed from R29.')
