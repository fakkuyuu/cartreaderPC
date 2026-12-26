"""Compile the R24 and R25 firmware sections against identical traced mock I/O."""
import json
from pathlib import Path
import subprocess as sp
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
base=sys.argv[1] if len(sys.argv)>1 else json.loads((HERE.parent/'request.json').read_text())['base']


def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],text=True,cwd=ROOT)


def region(text,start,end):
    a=text.index(start)
    return text[a:text.index(end,a)]


def fram(ref,ns):
    text=source(ref,'N64.ino')
    code=region(text,'  Flashram functions\n','/******************************************\n  Rom functions')
    code=code[code.index('*/')+2:]
    return ('namespace '+ns+' {\nbyte waitForFram(byte);\nvoid eraseFram();\n'
            'unsigned long blankcheck_N64(byte);\n'+code+'}\n')


code=region(source('HEAD','PcStorage.cpp'),'void shortDelayMs(uint8_t ms) {','void PcSerial::flush()')
code+=region(source('HEAD','Cart_Reader.ino'),'// Keep the file object','// soft reset Arduino:')
code+=fram(base,'original')+fram('HEAD','candidate')
with tempfile.TemporaryDirectory() as path:
    folder=Path(path)
    (folder/'selected.h').write_text(code)
    for mode in [[],['-DENABLE_GBX','-DENABLE_N64','-DENABLE_NES']]:
        exe=folder/'test'
        sp.run(['g++','-include',ROOT/'Cart_Reader/CompactState.h','-include',ROOT/'Cart_Reader/PackedMessages.h','-std=gnu++11','-Wall','-Werror','-Os','-flto','-I',folder,*mode,
                HERE/'events.cpp','-o',exe],check=True)
        sp.run([exe],check=True,timeout=30)
