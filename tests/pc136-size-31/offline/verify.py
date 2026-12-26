"""Verify R31 summary, AVR images, linked message data and output paths."""
from collections import Counter
import json
from pathlib import Path
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent/'pc136-size-30'
R30 = runpy.run_path(str(OLD/'offline/verify.py'))
image = R30['image']


def raw_messages(folder, mode):
    """Keep local PSTR counts per function and global phrases by name."""
    data = (folder/(mode+'-loader-check.bin')).read_bytes()
    nm = (folder/mode/'avr-nm.txt').read_text()
    by_function, named = Counter(), set()
    for addr, size, name in re.findall(r'^(\w+) (\w+) [Tt] (.+)$', nm, re.M):
        start = int(addr, 16)
        raw = data[start:start+int(size, 16)]
        if not raw.endswith(b'\0'):
            continue
        if name.endswith('::__c'):
            by_function[name.removesuffix('::__c'), raw[:-1]] += 1
        elif name.startswith('SharedFlashText::'):
            named.add((name.split('::')[-1], raw[:-1]))
    return by_function, named


def check_calls(folder):
    R30['check_calls'](folder)
    # Check the actual AVR arrays, including the decoder tree and pgm_read_byte's
    # near-address limit. Decode independently, with bounds on every message.
    sketch = HERE.parents[1]/'Cart_Reader'
    phrases = dict(re.findall(r'static constexpr char (\w+)\[\] PROGMEM = "([^"\\]*)";',
                              (sketch/'SharedFlashText.h').read_text(encoding='utf-8')))
    literals = set()
    for tab in sketch.glob('*.ino'):
        literals.update(re.findall(r'UI_TEXT\("([^"\\]*)"\)', tab.read_text(encoding='utf-8')))
    binary = (folder/'both-loader-check.bin').read_bytes()
    nm = (folder/'both/avr-nm.txt').read_text()
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    assert 'PackedUi::codes' not in nm
    assert not re.search(r' [BbDd] .*::(?:encoded|edges)$', nm, re.M)
    objects = re.findall(r'^(\w+) (\w+) [Tt] (.*::(?:edges|encoded))$', nm, re.M)

    def read(addr, size):
        start, length = int(addr, 16), int(size, 16)
        assert 0 < start < start+length <= 65536
        return binary[start:start+length]

    edges, = [read(a, n) for a, n, name in objects if name.startswith('PackedUi::emitMessage(')]
    assert len(edges) == 190

    def decode(data):
        out = bytearray()
        node = 0
        for i, value in enumerate(data):
            for _ in range(8):
                node = edges[2*node + (value & 1)]
                value >>= 1
                if node == 128:
                    assert i == len(data)-1 and value == 0
                    return out.decode('ascii')
                if node > 128:
                    out.append(node & 127)
                    node = 0
        raise AssertionError('Missing packed terminator')

    by_function, named = raw_messages(folder, 'both')
    shared = set()
    count = 0
    for addr, size, name in objects:
        if not name.endswith('::encoded'):
            continue
        text = decode(read(addr, size))
        key = re.search(r'SharedFlashText::(\w+)', name)
        if key:
            assert text == phrases[key[1]] and key[1] not in shared, (name, text)
            shared.add(key[1])
            # Unconverted users may still require the plain array as well.
            named.add((key[1], text.encode('ascii')))
        else:
            assert text in literals, (name, text)
            by_function[name.removesuffix('::encoded'), text.encode('ascii')] += 1
        count += 1
    original, phrases_before = raw_messages(folder, 'before')
    assert original == by_function, (original-by_function, by_function-original)
    assert named == phrases_before, named ^ phrases_before
    calls = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<PackedUi::(\w+)\(', listing)
    assert count >= 200 and len(shared) >= 50 and len(calls) >= 200
    assert calls.count('emitMessage') >= 4 and calls.count('packedMessage') >= 2
    return dict(packed=count, shared=len(shared), calls=len(calls))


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
