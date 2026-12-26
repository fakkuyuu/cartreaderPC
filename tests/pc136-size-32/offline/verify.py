"""Verify R32 summary, AVR images, linked messages and direct 32-bit state accesses."""
from collections import Counter
import json
from pathlib import Path
import re
import runpy
import sys
import struct

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent/'pc136-size-31'
R31 = runpy.run_path(str(OLD/'offline/verify.py'))
image = R31['image']


def packed(folder, mode):
    """Compare R31's encoded arrays and decoder tree including function ownership."""
    data = (folder/(mode+'-loader-check.bin')).read_bytes()
    nm = (folder/mode/'avr-nm.txt').read_text()
    assert not re.search(r' [BbDd] .*::(?:encoded|edges)$', nm, re.M)
    entries = Counter()
    for a, n, name in re.findall(r'^(\w+) (\w+) [Tt] (.*::(?:edges|encoded))$', nm, re.M):
        start, size = int(a,16), int(n,16)
        assert 0 < start < start+size <= 65536
        entries[name, data[start:start+size]] += 1
    assert sum(entries.values()) >= 201
    return entries


def check_calls(folder):
    R31['R30']['check_calls'](folder)
    assert packed(folder, 'before') == packed(folder, 'both')
    assert R31['raw_messages'](folder, 'before') == R31['raw_messages'](folder, 'both')
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    calls = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<PackedUi::(\w+)\(', listing)
    assert len(calls) >= 200 and calls.count('emitMessage') >= 4 and calls.count('packedMessage') >= 2
    # Match the entire body, including register order and addresses, to four
    # LDS or STS instructions and RET. No scratch RAM or extra bus operations.
    data = (folder/'both-loader-check.bin').read_bytes()
    nm = (folder/'both/avr-nm.txt').read_text()
    fields = {name:int(a,16)-0x800000 for a,name in re.findall(
        r'^(\w+) 00000004 [Bb] (cartSize|sramSize|fileSize|writeErrors)$', nm, re.M)}
    found = set()
    for a,n,op,name in re.findall(r'^(\w+) (\w+) [Tt] (?:unsigned long|void) (load|store)State32<(\w+)>\(', nm, re.M):
        start, size = int(a,16), int(n,16)
        opcode = 0x9000 if op == 'load' else 0x9200
        expected = b''.join(struct.pack('<HH', opcode | ((22+i) << 4), fields[name]+i)
                            for i in range(4)) + b'\x08\x95'
        assert data[start:start+size] == expected, (folder, op, name)
        assert (op,name) not in found
        found.add((op,name))
    assert found == ({('load',x) for x in ('cartSize','sramSize','fileSize','writeErrors')}
                     | {('store','cartSize'),('store','sramSize')}), (folder,found)
    return dict(state_accessors=len(found), packed_calls=len(calls))


def main(root):
    rows = json.loads((root/'measurements.json').read_text())
    if (HERE/'measurements.json').exists():
        assert rows == json.loads((HERE/'measurements.json').read_text())
    prev = json.loads((OLD/'measurements.json').read_text())
    request = json.loads((HERE/'request.json').read_text())
    assert len(rows) == len(prev) == len({r['key'] for r in rows}) == 101
    for i, (row, old) in enumerate(zip(rows, prev)):
        assert row['key'] == old['key'] and row['before'] == old['both'] and row['pass']
        assert row['both']['flash'] < row['before']['flash'] and row['both']['ram'] == row['before']['ram']
        if i >= 8:
            continue
        batches = list(root.glob(f'measurements-{i}-attempt-*'))
        batch = max(batches, key=lambda p: int(p.name.split('-')[-1])) if batches else root
        folder = batch/row['key']
        assert row == json.loads((batch/f'shard-{i}.json').read_text())[0]
        guard = json.loads((folder/'both/protected-comparison.json').read_text())
        assert guard == row['guard'] and guard['status'] == 'ok'
        assert guard['head'] == request['candidates'][0]['head'] and guard['baseline'] == request['base']
        assert not any(guard[k] for k in ('support_changes', 'kernel_changes', 'pc_changes'))
        assert guard['compared_pc_function_count'] >= 24 and guard['compared_support_function_count'] == 11
        addr = image(folder, 'before', row['before'])
        assert image(folder, 'both', row['both']) == addr
        print(row['key'], hex(addr), check_calls(folder))


if __name__ == '__main__':
    main(Path(sys.argv[1]))
