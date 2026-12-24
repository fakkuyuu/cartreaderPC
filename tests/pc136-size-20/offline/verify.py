"""Verify the eight primary measurement folders against measurements.json."""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys


def ihex(file):
    offset = 0
    data = bytearray()
    lines = file.read_text().splitlines()
    for i, line in enumerate(lines):
        assert line.startswith(':')
        record = bytes.fromhex(line[1:])
        assert len(record) == record[0] + 5 and sum(record) % 256 == 0
        address = int.from_bytes(record[1:3], 'big')
        kind, payload = record[3], record[4:-1]
        if kind == 0:
            assert offset + address == len(data)
            data.extend(payload)
        elif kind in (2, 4):
            assert address == 0 and len(payload) == 2
            offset = int.from_bytes(payload, 'big') << (4 if kind == 2 else 16)
        else:
            assert i == len(lines) - 1 and line == ':00000001FF'
    assert lines[-1] == ':00000001FF'
    return data


def verify(folder, mode, info, limit):
    binary = (folder/(mode+'-loader-check.bin')).read_bytes()
    assert hashlib.sha256(binary).hexdigest() == info['sha256']
    assert len(binary) == info['flash'] and (len(binary)+255)//256*256 <= limit
    assert binary == ihex(folder/(mode+'.hex'))
    elf = (folder/mode/'firmware.elf').read_bytes()
    assert elf[:6] == b'\x7fELF\x01\x01' and struct.unpack_from('<H',elf,18)[0] == 83
    start, = struct.unpack_from('<I',elf,28)
    step, count = struct.unpack_from('<HH',elf,42)
    image = bytearray()
    ram = 0
    for i in range(count):
        kind,off,virt,phys,length,mem = struct.unpack_from('<6I',elf,start+i*step)
        if kind != 1:
            continue
        if virt >= 0x800000:
            ram += mem
        if length:
            assert phys == len(image)
            image.extend(elf[off:off+length])
    assert image == binary and ram == info['ram']


def wrappers(folder):
    dump = (folder/'both/avr-objdump.txt').read_text(errors='replace').splitlines()
    durations = []
    outputs = []
    for i, line in enumerate(dump):
        label = re.match(r'^\w+ <(?:void fixedDelayMs<(\d+)u>\(\)|(print(?:Line)?)AndRefresh\(.*\))>:',line)
        if not label:
            continue
        ops = [s for s in dump[i+1:i+14] if re.match(r'^\s+[0-9a-f]+:\s',s)]
        if label[1]:
            ms = int(label[1])
            for j in range(4):
                op = re.search(r'\bldi\s+r(\d+), 0x(\w+)',ops[j])
                assert int(op[1]) == 22+j and int(op[2],16) == (ms >> (8*j)) & 255
            assert re.search(r'\br?jmp\b.*<delay>',ops[4])
            durations.append(ms)
        else:
            name = 'println' if label[2] == 'printLine' else 'print'
            assert re.search(r'\br?call\b.*<'+name+r'_Msg\(__FlashStringHelper const\*\)>',ops[0])
            assert re.search(r'\br?jmp\b.*<display_Update\(\)>',ops[1])
            outputs.append(name)
    assert sorted(durations) == [10,20,50,100,200,300,400,500,1000,3000]
    assert sorted(outputs) == ['print','println']
    return sorted(durations)


if __name__ == '__main__':
    root = Path(sys.argv[1])
    ref = Path(__file__).resolve().parents[1] / 'measurements.json'
    rows = json.loads(ref.read_text())
    assert rows == json.loads((root/'measurements.json').read_text())
    assert len(rows) == 101 and all(r['pass'] for r in rows)
    for i, r in enumerate(rows[:8]):
        assert r == json.loads((root/f'shard-{i}.json').read_text())[0]
        folder = root/r['key']
        for mode in ('before','both'):
            verify(folder,mode,r[mode],245760 if 'HW3' in r['key'] else 253952)
        print('PASS',folder.name,r['both']['flash'],r['both']['ram'],wrappers(folder))
