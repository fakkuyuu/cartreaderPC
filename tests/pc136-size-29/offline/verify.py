"""Verify R29 summary, AVR images, shared calls and the exact four-byte increment."""
import json
from pathlib import Path
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent/'pc136-size-28'
R28 = runpy.run_path(str(OLD/'offline/verify.py'))
image = R28['R27']['image']


def check_calls(folder):
    R28['check_calls'](folder)
    nm = (folder/'both/avr-nm.txt').read_text()
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    sites = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<([^(\n]+)\(', listing)
    names = ['countVerifyMismatch', 'pcPrintSdValue', 'pcPrintSdValueLine', 'printSpaceLine']
    counts = {k: sites.count(k) for k in names}
    assert min(counts.values()) >= 2, (folder, counts)
    (addr, size), = re.findall(r'^(\w+) (\w+) [Tt] countVerifyMismatch\(unsigned long&\)', nm, re.M)
    binary = (folder/'both-loader-check.bin').read_bytes()
    start = int(addr, 16)
    # movw Z,r24; load Z..Z+3; subtract 0xffffffff with carry; store Z..Z+3; ret
    assert binary[start:start+int(size, 16)] == bytes.fromhex(
        'fc01 4081 5181 6281 7381 4f5f 5f4f 6f4f 7f4f 4083 5183 6283 7383 0895')
    return counts


def main(root):
    rows = json.loads((root/'measurements.json').read_text())
    if (HERE/'measurements.json').exists():
        assert rows == json.loads((HERE/'measurements.json').read_text())
    prev = json.loads((OLD/'measurements.json').read_text())
    request = json.loads((HERE/'request.json').read_text())
    assert len(rows) == len(prev) == len({r['key'] for r in rows}) == 101
    for i, (row, old) in enumerate(zip(rows, prev)):
        assert row['key'] == old['key'] and row['before'] == old['both'] and row['pass']
        assert all(row['both'][k] <= row['before'][k] for k in ('flash', 'ram'))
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
