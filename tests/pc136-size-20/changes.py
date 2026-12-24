"""Reproduce the two isolated edits from the R19 sketch for review and tests."""
from pathlib import Path
import re
import subprocess
import sys

BASE = 'fee0eeaee7c4b0506e15b9b53f0736cb40590233'
# R19 source lines in cartridge command sequences independently extracted by
# the round 5/8/9/10/11 hardware trace tests. Keep these literal calls intact.
# Also preserve the complete NES chip creation and PRG/CHR dispatcher
# source. R16 compares every mapper case with the firmware before compaction.
KEEP = {'NES': set(range(1300,1450)) | set(range(2170,4400)), 'N64':{3266},'GB':{2081,2331},'GBM':{631,532},'MD':{296,298,308}}
FILES = 'Cart_Reader FLASH GB GBA GBS GBM N64 NES MD SFM SNES SMS SV ST PCE MSX VBOY WS'.split()
DELAYS = (10,20,50,100,200,300,400,500,1000,3000)
WAIT = re.compile(r'(?m)^([ \t]*)delay\((\d+)\);')
PAIR = re.compile(r'(?m)^([ \t]*)(print(?:ln)?)_Msg\(((?:F|FS)\([^\n;]*\))\);[ \t]*\n\1display_Update\(\);')


def source(ref,name):
    return subprocess.check_output(['git','show',ref+':Cart_Reader/'+name+'.ino'])


def rewrite(name,data,mode='both'):
    newline = '\r\n' if b'\r\n' in data else '\n'
    text = data.decode().replace('\r\n','\n')
    if name=='Cart_Reader' and mode!='before':
        marker = '#include "AutoOptimize.h"\n'
        assert text.count(marker)==1
        text=text.replace(marker,marker+'#include "CompactUi.h"\n')
    if mode in ('both','delay'):
        def wait(m):
            if int(m[2]) not in DELAYS or m.string.count('\n',0,m.start())+1 in KEEP.get(name,()):
                return m[0]
            return m[1]+'fixedDelayMs<'+m[2]+'>();'
        text=WAIT.sub(wait,text)
    if mode in ('both','display'):
        def combine(m):
            if m.string.count('\n',0,m.start())+1 in KEEP.get(name,()):
                return m[0]
            helper='printLineAndRefresh' if m[2]=='println' else 'printAndRefresh'
            return m[1]+helper+'('+m[3]+');'
        text=PAIR.sub(combine,text)
    return text.replace('\n',newline).encode()


if __name__=='__main__':
    waits=messages=0
    for name in FILES:
        out=Path('Cart_Reader',name+'.ino')
        expected=rewrite(name,source(sys.argv[1] if len(sys.argv)>1 else BASE,name))
        waits+=expected.count(b'fixedDelayMs<')
        messages+=expected.count(b'printLineAndRefresh(')+expected.count(b'printAndRefresh(')
        if '--write' in sys.argv:
            out.write_bytes(expected)
        assert out.read_bytes().replace(b'\r\n',b'\n')==expected.replace(b'\r\n',b'\n'),name
    print('PASS',waits,'fixed waits and',messages,'adjacent print/refresh pairs')
