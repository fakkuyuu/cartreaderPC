"""Summarize the newest complete batch for every shard, including failures."""

from pathlib import Path
import json
import os
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "pc136-size-18"))
from profiles import rows as plan

root = Path(sys.argv[1])
records = []
latest = {}
for path in root.glob("measurements-*-attempt-*"):
    _, shard, _, attempt = path.name.split("-")
    if shard not in latest or latest[shard][0] < int(attempt):
        latest[shard] = int(attempt), path
for shard, (_, path) in latest.items():
    f = path / f"shard-{shard}.json"
    if f.exists():
        records.extend(json.common(f.read_text()))
index = {r["key"]: r for r in records}
ordered = [index[r["key"]] for r in plan() if r["key"] in index]
(root / "measurements.json").write_text(
    json.dumps([r for r in ordered if "programmer-" not in r["key"]], indent=2) + "\n"
)
(root / "programmers.json").write_text(
    json.dumps([r for r in ordered if "programmer-" in r["key"]], indent=2) + "\n"
)
table = [
    "| Profile | R32 | Common | Formats | Programmer | R33 | Change | RAM |",
    "|---|---:|---:|---:|---:|---:|---:|---:|",
]
for r in ordered:
    print("R33_RECORD", json.dumps(r, separators=(",", ":")))
    delta = r["both"]["flash"] - r["before"]["flash"]
    if "common" in r:
        table.append(
            "| "
            + " | ".join(
                map(
                    str,
                    [r["key"]]
                    + [
                        r[k]["flash"] if k in r else "-"
                        for k in ["before", "common", "formats", "programmer", "both"]
                    ]
                    + [delta, r["both"]["ram"]],
                )
            )
            + " |"
        )
    if not r["pass"]:
        print("FAIL", r["key"], delta, r.get("guard", {}).get("status"))
table.append("\nProfiles verified: " + str(sum(r["pass"] for r in ordered)) + "/103")
targets = [r for r in ordered if "-programmer-" in r["key"]]
for r in targets:
    limit = 245760 if "HW3" in r["key"] else 253952
    table.append(f"{r['key']} headroom: {limit - r['both']['flash']} B")
print("\n".join(table))
if "GITHUB_STEP_SUMMARY" in os.environ:
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a") as f:
        print("\n".join(table), file=f)
assert len(ordered) == len(records) == 103 and all(r["pass"] for r in ordered)
assert len(targets) == 2 and all(r["before"]["flash"] - r["both"]["flash"] >= 1710 for r in targets)
