"""Merge only complete matching surveys. A size win is not hardware approval."""
from itertools import combinations
import csv
import json
from pathlib import Path
import sys
from sweep import BASE, CORES, FLAG, VIC20_FIX, plan, retry


def reuse():
    # Whole-image measurements from run 51243222355, with the failed HW3
    # VIC-20 rows removed. Verify the original build selection before reuse.
    expected = {r['key']:r for r in plan() if not retry(r)}
    rows = []
    with Path(__file__).with_name('reference.csv').open() as f:
        for r in csv.DictReader(f):
            spec = expected.pop(r['key'])
            assert spec['board']==r['board'] and spec['systems']==r['systems'].split('+')
            assert spec['flash']==bool(int(r['flash_write']))
            rows.append(dict(**spec, base=dict(flash=int(r['before']),ram=int(r['ram_before'])),
                             trial=dict(flash=int(r['after']),ram=int(r['ram_after']))))
    assert not expected
    return rows


def report(records, mode):
    if mode == 'repair':
        records = reuse() + records
    wanted = plan(mode)
    index = {r['key']:r for r in records}
    assert len(records) == len(index) == len(wanted), 'missing or duplicate rows'
    rows = []
    covered = set()
    tested = set()
    for spec in wanted:
        key = spec['key']
        r = index[key]
        assert all(r[k]==v for k,v in spec.items()), key
        old, new = r['base'],r['trial']
        item = dict(key=key,board=r['board'],flash_write=r['flash'],systems='+'.join(r['systems']),
                    before=old.get('flash'),after=new.get('flash'),delta=None,
                    ram_before=old.get('ram'),ram_after=new.get('ram'),decision='error')
        if 'error' not in old and 'error' not in new:
            item['delta'] = new['flash']-old['flash']
            limit = 245760 if r['board']=='HW3' else 253952
            if new['flash']>limit or new['ram']>8192:
                item['decision']='over-limit'
            elif new['ram']>old['ram']:
                item['decision']='ram-growth'
            else:
                item['decision']='shortlist' if item['delta']<0 else 'keep'
            if key.startswith('single-'):
                tested.add(key[7:])
            if key.startswith(('cover-','pair-')):
                covered.update(combinations(r['systems'],2))
        rows.append(item)
    return dict(base=BASE,vic20_fix=VIC20_FIX,mode=mode,flag=FLAG,singles=len(tested),pairs=len(covered),
                missing_pairs=sorted(set(combinations(CORES,2))-covered),
                failures=[r['key'] for r in rows if r['decision']=='error'],
                smaller=sum(r['decision']=='shortlist' for r in rows), rows=rows)


if __name__=='__main__':
    directory = Path(sys.argv[1])
    records = [r for f in sorted(directory.glob('shard-*.json')) for r in json.loads(f.read_text())]
    result = report(records,sys.argv[2])
    (directory/'results.json').write_text(json.dumps(result,indent=2)+'\n')
    with (directory/'comparison.csv').open('w',newline='') as f:
        out = csv.DictWriter(f,fieldnames=result['rows'][0])
        out.writeheader()
        out.writerows(result['rows'])
    print('## PC136 size survey\n')
    print(f"{len(records)} profiles, {result['singles']} individual systems, {result['pairs']}/990 pairs covered, "
          f"{result['smaller']} smaller, {len(result['failures'])} build failures.\n")
    print('Shortlisted builds need a separate verification of timing-sensitive code.\n')
    print('| Board / sample | Base | Trial | Change | Decision |\n|---|---:|---:|---:|---|')
    for r in result['rows']:
        if not r['key'].startswith('pair-') or r['decision'] == 'error':
            print('| {key} | {before} | {after} | {delta} | {decision} |'.format(**r))
