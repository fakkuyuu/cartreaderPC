#!/usr/bin/env python3
"""Validate phase 41 requests and retain the existing candidate-ledger schema."""
from __future__ import annotations
import argparse
import json
import os
import re
import subprocess
from pathlib import Path


def read(path):
    return json.loads(Path(path).read_text(encoding="utf-8-sig"))


def save(path, value):
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def prepare(repo, out, ledger):
    request = read(repo / "tests/phase41/request.json")
    assert re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}", request["id"])
    assert request["mode"] in ("baseline", "full")
    assert re.fullmatch(r"[0-9a-f]{40}", request["base"])
    assert request["acceptance_policy"] == "flash_and_ram_nonincreasing_at_least_one_decreases"
    assert type(request["auto_integrate"]) is bool
    candidates = request["candidates"]
    assert (not candidates and not request["auto_integrate"]) if request["mode"] == "baseline" else 1 <= len(candidates) <= 16
    assert len({item["id"] for item in candidates}) == len(candidates)
    assert len({item["head"] for item in candidates}) == len(candidates)
    for item in candidates:
        assert re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}", item["id"])
        assert re.fullmatch(r"[0-9a-f]{40}", item["head"])
        assert item["reviewed"] is True and item["target"] and item["description"] and item["functions"]
        subprocess.run(["git", "-C", str(repo), "fetch", "--no-tags", "origin", item["head"]], check=True)
        parents = subprocess.check_output(["git", "-C", str(repo), "rev-list", "--parents", "-n", "1", item["head"]], text=True).split()
        assert parents == [item["head"], request["base"]], "Candidate must be one commit from base"
    out.mkdir(parents=True, exist_ok=True)
    subprocess.run(["python", str(repo / ".github/scripts/size-candidate-ledger.py"), "precheck", "--repo", str(repo), "--request", str(repo / "tests/phase41/request.json"), "--ledger", str(ledger), "--out", str(out / "precheck.json")], check=True)
    precheck = read(out / "precheck.json")
    save(out / "request.json", request)
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as stream:
        print("mode=" + request["mode"], file=stream)
        print("count=" + str(len(precheck["eligible"])), file=stream)
        print("matrix=" + json.dumps(precheck["eligible"] or [{"id": "__noop__"}], separators=(",", ":")), file=stream)
        print("auto_integrate=" + str(request["auto_integrate"]).lower(), file=stream)


def aggregate(repo, out):
    request = read(repo / "tests/phase41/request.json")
    precheck = read(repo / "phase41-precheck/precheck.json")
    report = {"schema": 1, "run_id": os.environ["GITHUB_RUN_ID"], "run_attempt": os.environ["GITHUB_RUN_ATTEMPT"],
              "workflow_commit": os.environ["GITHUB_SHA"], "status": "ok", "request": request, "candidates": []}
    for item in precheck["candidates"]:
        candidate = item["candidate"]
        row = {"candidate": candidate, "status": "duplicate_skipped" if item["status"] == "duplicate" else "missing", "results": []}
        path = repo / "phase41-candidates" / ("phase41-candidate-" + candidate["id"]) / "results.json"
        if not item["skip"]:
            try:
                result = read(path)
                assert result["request"] == {"id": candidate["id"], "base": request["base"], "head": candidate["head"]}
                assert all(str(result[key]) == str(report[key]) for key in ("run_id", "run_attempt", "workflow_commit"))
                row.update({key: value for key, value in result.items() if key not in ("schema", "request", "run_id", "run_attempt", "workflow_commit")})
            except Exception as exc:
                row["error"] = str(exc)
                report["status"] = "partial_or_failed"
        if row["status"] not in ("ok", "duplicate_skipped"):
            report["status"] = "partial_or_failed"
        report["candidates"].append(row)
    save(out / "results.json", report)
    lines = ["# Phase 41 independent FAST measurements", "", "Base: `" + request["base"] + "`.", "", "| Candidate | Flash delta B | RAM delta B | Speed guard | Status |", "| --- | ---: | ---: | --- | --- |"]
    for row in report["candidates"]:
        lines.append("| {id} | {flash} | {ram} | {guard} | {status} |".format(id=row["candidate"]["id"], flash=row.get("flash_delta", ""), ram=row.get("ram_delta", ""), guard=(row.get("speed_guard") or {}).get("status", ""), status=row["status"]))
    (out / "results.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("prepare", "aggregate"))
    parser.add_argument("--repo", type=Path, default=Path.cwd())
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--ledger", type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.command == "prepare":
        prepare(args.repo, args.out, args.ledger)
    else:
        aggregate(args.repo, args.out)


if __name__ == "__main__":
    main()
