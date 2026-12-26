"""Summarize the newest complete batch for every shard, including failures."""
from pathlib import Path
import json
import os
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'pc136-size-18'))
from sweep import plan

root=Path(sys.argv[1])
records=[]
latest={}
for path in root.glob('measurements-*-attempt-*'):
    _,shard,_,attempt=path.name.split('-')
    if shard not in latest or latest[shard][0]<int(attempt):
        latest[shard]=int(attempt),path
for shard,(_,path) in latest.items():
    f=path/f'shard-{shard}.json'
    if f.exists():
        records.extend(json.loads(f.read_text()))
index={r['key']:r for r in records}
ordered=[index[r['key']] for r in plan() if r['key'] in index]
(root/'measurements.json').write_text(json.dumps(ordered,indent=2)+'\n')
table=['| Profile | R30 | Literals | Phrases | Options | R31 | Change | RAM |',
       '|---|---:|---:|---:|---:|---:|---:|---:|']
for r in ordered:
    print('R31_RECORD',json.dumps(r,separators=(',',':')))
    delta=r['both']['flash']-r['before']['flash']
    if 'literals' in r:
        table.append('| '+' | '.join(map(str,[r['key']]+[r[k]['flash'] if k in r else '-' for k in ['before','literals','phrases','options','both']]+[delta,r['both']['ram']]))+' |')
    if not r['pass']:
        print('FAIL',r['key'],delta,r.get('guard',{}).get('status'))
table.append('\nProfiles verified: '+str(sum(r['pass'] for r in ordered))+'/101')
# usual-subset-* are separate coverage cases, not the four 14-system builds.
usual_keys = {f'usual-HW{board}-{flag}' for board in (3, 5) for flag in (0, 1)}
usual = [r['before']['flash']-r['both']['flash'] for r in ordered if r['key'] in usual_keys]
table.append('Usual 14-system builds saving at least 1,000 B: '+str(sum(x >= 1000 for x in usual))+'/4')
print('\n'.join(table))
if 'GITHUB_STEP_SUMMARY' in os.environ:
    with open(os.environ['GITHUB_STEP_SUMMARY'],'a') as f:
        print('\n'.join(table),file=f)
assert len(ordered)==len(records)==101 and all(r['pass'] for r in ordered)
assert len(usual) == 4 and min(usual) >= 1000, usual
