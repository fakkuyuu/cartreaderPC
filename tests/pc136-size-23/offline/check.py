"""Build old and new source bodies into one host executable with traced I/O."""
import json
from pathlib import Path
import re
import subprocess as sp
import sys
import tempfile

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[2]
base=sys.argv[1] if len(sys.argv)>1 else json.loads((HERE.parent/'request.json').read_text())['base']


def source(ref,name):
    return sp.check_output(['git','show',ref+':Cart_Reader/'+name],text=True,cwd=ROOT)


def definition(text,name):
    m=re.search(r'^(?:static |void |byte )[^;\n{}]*\b'+name+r'\([^;{}]*\) \{\n.*?^\}',text,re.S|re.M)
    assert m,name
    return m[0]+'\n'


def generate(ref,new):
    sfm=source(ref,'SFM.ino')
    msx=source(ref,'MSX.ino')
    names=['sendReproCommandR4_SFM','resetFlash_SFM','idFlash_SFM','readSectorProtection_SFM',
           'printMapping','readMapping','blankcheckMapping_SFM','prepareSfmPageBufferP52']
    if new:
        names[:1]=['sendReproCommandR4_SFM','selectMappingPage_SFM','resetMappingPair_SFM']
    if not new: names.remove('sendReproCommandR4_SFM')
    body=''.join(definition(sfm,n) for n in names)
    # R30 shares the same open and fatal SD error branch with other readers.
    if 'requireOutputOrSdError();' in body:
        body=definition(source(ref,'Cart_Reader.ino'),'requireOutputOrSdError')+body
    if new:
        body+=definition(msx,'readBlocks_MSX')
    body+=definition(msx,'readSegment_MSX')+definition(msx,'readMappedBanksR89_MSX')
    return 'namespace '+('candidate' if new else 'original')+' {\n'+body+'}\n'


cpp=source('HEAD','PcStorage.cpp')
code=generate(base,False)+generate('HEAD',True)
code+=definition(cpp,'pcPrintFlash')+definition(cpp,'pcPrintlnFlash')
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    (folder/'selected.h').write_text(code)
    sp.run(['g++','-include',ROOT/'Cart_Reader/PackedMessages.h','-std=gnu++17','-O2','-Wall','-Werror','-I',folder,HERE/'events.cpp','-o',folder/'run'],check=True)
    sp.run([folder/'run'],check=True)
