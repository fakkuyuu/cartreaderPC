"""Screen per-function options in disposable copies of R21, never in Config.h."""
import bisect
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess as sp
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent/'pc136-size-18'))
from sweep import CONFIG, configure, plan

OPTIONS = [
    'default', 'no-move-loop-invariants', 'no-ivopts', 'no-tree-loop-optimize',
    'no-tree-loop-im', 'no-tree-ter', 'no-tree-pre', 'no-tree-dominator-opts',
    'ira-region=one', 'ira-algorithm=priority', 'no-split-wide-types', 'no-tree-scev-cprop',
    'no-expensive-optimizations', 'no-gcse', 'no-tree-forwprop', 'no-caller-saves',
    'no-tree-reassoc', 'no-tree-fre', 'no-tree-copy-prop', 'no-schedule-insns2'
]
DECLS = """
static void writeReproWordsR6_N64(unsigned long,byte,byte)
static void modify369in1R7(byte,byte*)
static void writeReproBufferR8_GBA(unsigned long,byte,bool)
void read369in1(byte,byte)
static void verifyAccessoryRange_N64(unsigned long,unsigned long)
static void transferCfiFileR6_MD(bool)
static void writeReproR9_MD(bool)
static void programReproBanksR7_GB(byte,byte)
static void programA29040DataR3_NES(uint32_t,uint32_t,void (*)(uint16_t,uint8_t),uint8_t (*)(uint16_t),char*)
void n64ControllerMenu()
static void enterNesSystemMenuR51()
void save_log()
uint32_t calculateCRC(char*,char*,unsigned long)
void read_rom_PCE()
void write_SFM(int,uint32_t)
static void configureMapperP16_NES()
static void readMappedBanksR89_MSX(uint16_t,uint8_t,uint8_t,uint16_t)
static void readRomBanksR89_SFM(word,word,long)
static void dumpPulseChrR65_NES(word,word,word,byte,byte)
static void writeBankR58_NES(size_t,size_t,size_t,void (*)(unsigned int,uint8_t))
void visitSramBanks_SNES(byte,long,long,long,void (*)(byte,long,long,byte),byte)
unsigned char questionBox_Display(const __FlashStringHelper*,char [7][20],uint8_t,uint8_t)
void fileBrowser(const __FlashStringHelper*)
""".strip().splitlines()
NAMES = [s.split('(')[0].split()[-1] for s in DECLS]


def stats(nm, dump):
    spans = []
    for line in nm.splitlines():
        x = line.split(maxsplit=3)
        if len(x)!=4 or x[2] not in ('T','t'):
            continue
        name = x[3].split('(')[0]
        if ')::' in x[3] or name not in NAMES or (name=='calculateCRC' and 'char*' not in x[3]):
            continue
        spans.append((int(x[0],16),int(x[1],16),name))
    spans.sort()
    starts = [r[0] for r in spans]
    totals = {}
    for addr,size,name in spans:
        part = totals.setdefault(name,[0,0,0])
        part[0] += size
    for m in re.finditer(r'(?m)^\s*([a-f0-9]+):\t[0-9a-f ]+\t(ldd|std)\b[^\n]*Y\+',dump):
        pc = int(m[1],16)
        i = bisect.bisect_right(starts,pc)-1
        if i>=0 and pc<spans[i][0]+spans[i][1]:
            totals[spans[i][2]][1 if m[2]=='ldd' else 2] += 1
    return totals


def probe(ide, shard, total):
    root = ide.parents[1]
    build = root/'build'
    build.mkdir()
    book = ide/'portable/sketchbook'
    src = book/'Cart_Reader'
    main = src/'Cart_Reader.ino'
    row = plan()[2]
    assert row['key']=='usual-HW3-1'
    (src/'Config.h').write_bytes(configure(row,CONFIG).replace('\n','\r\n').encode())
    marker = '#include "AutoOptimize.h"'
    original = main.read_text(encoding='utf-8')
    assert original.count(marker)==1
    tools = ide/'hardware/tools/avr/bin'
    cmd = [ide/'arduino-builder.exe','-compile','-hardware',ide/'hardware','-tools',ide/'tools-builder',
           '-tools',ide/'hardware/tools/avr','-built-in-libraries',ide/'libraries','-libraries',book/'libraries',
           '-fqbn','arduino:avr:mega:cpu=atmega2560','-build-path',build,main]
    elf = build/'Cart_Reader.ino.elf'
    for opt in OPTIONS[shard::total]:
        decls = '' if opt=='default' else '\n'.join(s+' __attribute__((optimize("'+opt+'")));' for s in DECLS)
        # Keep diagnostic declarations out of Arduino prototype generation.
        (src/'Trial.h').write_text(decls+'\n')
        main.write_text(original.replace(marker,marker+'\n#include "Trial.h"'),encoding='utf-8')
        shutil.rmtree(build/'sketch',ignore_errors=True)
        elf.unlink(missing_ok=True)
        sp.run(cmd,check=True,timeout=300)
        def tool(exe,*args):
            return sp.check_output([tools/('avr-'+exe+'.exe'),*args,elf]).decode(errors='replace')
        nm = tool('nm','-S','--size-sort','-C')
        dump = tool('objdump','-d','-z','-C')
        sizes = {k:int(n) for k,n in re.findall(r'^\s*(\.\w+)\s+(\d+)',tool('size','-A'),re.M)}
        out = root/'trial.bin'
        sp.run([tools/'avr-objcopy.exe','-O','binary','-j','.text','-j','.data',elf,out],check=True)
        data = out.read_bytes()
        result = dict(option=opt,flash=len(data),ram=sizes['.data']+sizes['.bss']+sizes.get('.noinit',0),
                      sha256=hashlib.sha256(data).hexdigest(),functions=stats(nm,dump))
        print('R22_PROBE',json.dumps(result,separators=(',',':')),flush=True)


if __name__=='__main__':
    probe(Path(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]))
