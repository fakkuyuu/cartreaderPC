"""Confirm the MD comparison rejects changes to timing, ports or EEPROM size references."""
import contextlib
import io
from pathlib import Path
import re
import shutil
import sys
import tempfile
from verify import examine


def check(folder):
    image=(folder/'both-loader-check.bin').read_bytes()
    symbols=(folder/'both/avr-nm.txt').read_text()
    pos=int(re.search(r'^(\w+) \w+ [Tt] writeWord_Acclaim_MD\(',symbols,re.M)[1],16)
    with tempfile.TemporaryDirectory() as tmp, contextlib.redirect_stdout(io.StringIO()):
        trial=Path(tmp)/'both'
        trial.mkdir()
        for name in ('avr-nm.txt','firmware.elf'):
            shutil.copyfile(folder/'both'/name,trial/name)
        output=trial.parent/'both-loader-check.bin'
        baseline=examine(folder/'before')['writeWord_Acclaim_MD']
        output.write_bytes(image)
        assert examine(trial)['writeWord_Acclaim_MD']==baseline
        for off in (0,58,60,64,76,110,114,130):
            changed=bytearray(image)
            changed[pos+off]^=1
            output.write_bytes(changed)
            try:
                candidate=examine(trial)['writeWord_Acclaim_MD']
            except AssertionError:
                continue
            assert candidate!=baseline,(folder,off)


if __name__=='__main__':
    root=Path(sys.argv[1])
    for group in ('basic','usual'):
        for board in ('HW3','HW5'):
            for flash in (0,1):
                check(root/f'{group}-{board}-{flash}')
    print('Detected all 64 changes in disposable copies.')
