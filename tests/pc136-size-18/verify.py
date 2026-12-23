"""Reconcile the nonstandard console builds with the frozen trial digests."""
import json
from pathlib import Path
import sys

from policy import decisions, samples
from sweep import plan


def check(records):
    rows = {r['key']:r for r in records}
    expected = {r['key'] for r in plan()[8:]}
    if len(records)!=len(expected) or set(rows)!=expected:
        raise ValueError(f'Incomplete or duplicate replay. Missing {sorted(expected-set(rows))}')
    picks = decisions()
    measurements = {r['key']:m for r,m in samples()}
    failures = []
    for key in sorted(rows):
        image = rows[key]['actual']
        policy = picks[key]
        variant = policy['winner']
        assert variant in ('all','baseline')
        digest = measurements[key]['trial_sha256' if variant=='all' else 'base_sha256']
        flash, ram = policy[variant]
        if image!=dict(flash=flash,ram=ram,sha256=digest):
            failures.append(key)
    print(f"{len(expected)-len(failures)}/{len(expected)} extra profiles matched expected Flash, RAM and program SHA-256.")
    if failures:
        raise ValueError(f'Changed images: {failures}')


if __name__=='__main__':
    check([r for f in Path(sys.argv[1]).glob('verify-*.json') for r in json.loads(f.read_text())])
