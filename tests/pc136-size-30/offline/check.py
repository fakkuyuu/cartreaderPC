"""Run the actual file-open wrappers and the SD log scanner against mock I/O."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from changes import ROOT, SKETCH, source

s = source('HEAD', SKETCH).decode().replace('\r\n', '\n')
start = s.index('static void __attribute__((noinline,noclone)) requireSelectedFileForRead() {')
stop = s.index('bool openNamedOutputFile() {', start)
out = s.index('static void __attribute__((noinline,noclone)) requireOutputOrSdError() {', stop)
end = s.index('// This line has a single space', out)
helpers = s[start:stop]+s[out:end]
assert s.count('sdLogScanCache.reset();') == 3
assert 'sdLogScanCache = SdLogLastHeader();' not in s

with tempfile.TemporaryDirectory() as tmp:
    work = Path(tmp)
    (work/'opens.h').write_text(helpers)
    for src in (HERE/'events.cpp', ROOT/'pc/test_sd_log_bulk.cpp'):
        exe = work/src.stem
        sp.run(['g++', '-std=gnu++11', '-Os', '-flto', '-Wall', '-Werror',
                '-I', ROOT/'Cart_Reader', '-I', work, src, '-o', exe], check=True)
        sp.run([exe], check=True, timeout=60)
