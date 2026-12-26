"""Verify R30 summary, AVR images, shared file opens and log cache resets."""
import json
from pathlib import Path
import re
import runpy
import sys

HERE = Path(__file__).resolve().parents[1]
OLD = HERE.parent/'pc136-size-29'
R29 = runpy.run_path(str(OLD/'offline/verify.py'))
image = R29['image']


def check_calls(folder):
    R29['check_calls'](folder)
    listing = (folder/'both/avr-objdump.txt').read_text(errors='replace')
    sites = re.findall(r'\br?(?:call|jmp)\s+[^<\n]*<([^(\n]+)\(', listing)
    names = ['SdLogLastHeader::reset', 'requireSelectedFileForRead', 'openSelectedOrReportMissing',
             'requireOutputOrSdError', 'requireOutputOrCreateError']
    counts = {k: sites.count(k) for k in names}
    assert min(counts.values()) >= 2, (folder, counts)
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
