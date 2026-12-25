"""Recheck unpacked R27 evidence without needing a packaged IDE or HEX files."""
from hashlib import sha256
import json
from pathlib import Path
import re
import runpy
import struct
import sys

HERE = Path(__file__).resolve().parents[1]
avr = runpy.run_path(str(HERE.parent/'pc136-size-26/offline/verify.py'))['avr']


def image(folder, mode, record):
    binary = (folder/(mode+'-loader-check.bin')).read_bytes()
    limit = 245760 if 'HW3' in folder.name else 253952
    assert sha256(binary).hexdigest() == record['sha256']
    assert len(binary) == record['flash'] and (len(binary)+255)//256*256 <= limit
    path = folder/mode/'firmware.elf'
    elf = path.read_bytes()
    assert elf[:6] == b'\x7fELF\x01\x01' and struct.unpack_from('<H',elf,18)[0] == 83
    start, = struct.unpack_from('<I',elf,28)
    step, count = struct.unpack_from('<HH',elf,42)
    code, ram = bytearray(), 0
    for i in range(count):
        kind, off, virt, phys, size, mem = struct.unpack_from('<6I',elf,start+i*step)
        if kind == 1:
            if virt >= 0x800000:
                ram += mem
            if size:
                assert phys == len(code)
                code.extend(elf[off:off+size])
    assert code == binary and ram == record['ram']
    (address,length), = [(a,n) for a,n,name in avr['elf_sram_objects'](path) if name=='sdBuffer']
    assert length == 512
    return address


def helpers(folder):
    nm = (folder/'both/avr-nm.txt').read_text()
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    sites = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<([^(\n]+)\(', listing)
    names = ['pcMenuChar','pcMenuRamLine','pcMenuNumber','resetVerifyCount',
             'storeDumpFolderNumber','nextSaveFolderNumber']
    counts = {n:sites.count(n) for n in names}
    assert min(counts.values()) >= 2, (folder,counts)
    # GBM ROM is available in all eight primary profiles. Only FLASH builds
    # include GBM mapping and only FLASH + SFM builds include the SFM call.
    expect_np = 1
    if folder.name.endswith('-1'):
        expect_np += 1 + int(folder.name.startswith('usual-'))
    counts['prepareNpDump'] = sites.count('prepareNpDump')
    assert counts['prepareNpDump']==expect_np, (folder,counts)
    # movw Z,r24 / st Z,r1 / std Z+1..3,r1 / ret. No adjacent byte is written.
    (start,size), = re.findall(r'^(\w+) (\w+) [Tt] resetVerifyCount\(unsigned long&\)', nm,re.M)
    binary = (folder/'both-loader-check.bin').read_bytes()
    offset = int(start,16)
    assert binary[offset:offset+int(size,16)] == bytes.fromhex('fc01 1082 1182 1282 1382 0895')
    return counts


def main(root):
    rows = json.loads((HERE/'measurements.json').read_text())
    base = json.loads((HERE.parent/'pc136-size-26/measurements.json').read_text())
    request = json.loads((HERE/'request.json').read_text())
    assert rows == json.loads((root/'measurements.json').read_text())
    assert len(rows) == len(base) == len({r['key'] for r in rows}) == 101
    for i,(row,old) in enumerate(zip(rows,base)):
        assert row['pass'] and row['key']==old['key'] and row['before']==old['both']
        assert all(row['both'][k]<=row['before'][k] for k in ('flash','ram'))
        if i>=8:
            continue
        folder = root/row['key']
        assert row==json.loads((root/f'shard-{i}.json').read_text())[0]
        guard = json.loads((folder/'both/protected-comparison.json').read_text())
        assert guard==row['guard'] and guard['status']=='ok'
        assert guard['head']==request['candidates'][0]['head'] and guard['baseline']==request['base']
        assert not any(guard[k] for k in ('support_changes','kernel_changes','pc_changes'))
        address = image(folder,'before',row['before'])
        assert image(folder,'both',row['both'])==address
        print(row['key'],hex(address),helpers(folder))


if __name__ == '__main__':
    main(Path(sys.argv[1]))
