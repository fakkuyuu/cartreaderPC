#!/usr/bin/env python3
"""Validate phase 41 requests and retain the existing candidate-ledger schema."""
from __future__ import annotations
import argparse
import json
import os
import re
import runpy
import subprocess
from pathlib import Path


def read(path):
    return json.loads(Path(path).read_text(encoding="utf-8-sig"))


def save(path, value):
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def emit_outputs(request, precheck):
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as stream:
        print("mode=" + request["mode"], file=stream)
        print("count=" + str(len(precheck["eligible"])), file=stream)
        print("matrix=" + json.dumps(precheck["eligible"] or [{"id": "__noop__"}], separators=(",", ":")), file=stream)
        print("auto_integrate=" + str(request["auto_integrate"]).lower(), file=stream)
        print("speed_validation=" + str(request["id"] == "phase53-fast14-db-all-three").lower(), file=stream)
        print("nes_sd_validation=" + str(request["id"] == "phase54-fast14-nes-sd-fastcrc").lower(), file=stream)
        print("nes_light_validation=" + str(request["id"] == "phase54-fast14-nes-sd-light").lower(), file=stream)
        print("text_db_validation=" + str(request["id"] == "phase56-fast14-indexed-text-unified").lower(), file=stream)
        print("source_run_id=" + str(request.get("source_run_id", os.environ["GITHUB_RUN_ID"])), file=stream)
        print("source_run_attempt=" + str(request.get("source_run_attempt", os.environ["GITHUB_RUN_ATTEMPT"])), file=stream)
        print("source_workflow_commit=" + str(request.get("source_workflow_commit", os.environ["GITHUB_SHA"])), file=stream)


def resume(repo, out, ledger):
    request = read(repo / "tests/phase49/request.json")
    original = read(out / "request.json")
    precheck = read(out / "precheck.json")
    execution = read(out / "source-run.json")
    jobs = read(out / "source-jobs.json")
    assert request["mode"] == "resume" and request["auto_integrate"] is True
    assert original["mode"] == "full"
    for key in ("id", "base", "acceptance_policy", "candidates", "calibration", "expected_base_flash", "expected_base_ram", "expected_hw5_flash", "expected_hw5_ram", "build_profile"):
        assert request.get(key) == original.get(key), "Resume changed the measured request field: " + key
    assert re.fullmatch(r"[1-9][0-9]*", str(request["source_run_id"]))
    assert re.fullmatch(r"[1-9][0-9]*", str(request["source_run_attempt"]))
    assert re.fullmatch(r"[0-9a-f]{40}", request["source_workflow_commit"])
    assert str(execution["id"]) == str(request["source_run_id"])
    assert str(execution["run_attempt"]) == str(request["source_run_attempt"])
    assert execution["head_sha"] == request["source_workflow_commit"]
    assert execution["path"] == ".github/workflows/phase49-size.yml"
    assert execution["head_branch"] == "experiment/size-reduction-fast-actions"
    assert execution["status"] == "completed"
    # A candidate guard/build failure must not discard other valid saved
    # measurements. The calibration and ledger-writing jobs must have passed.
    assert jobs["total_count"] == len(jobs["jobs"]), "Incomplete source job metadata"
    for name in ("prepare", "baseline", "aggregate"):
        matches = [job for job in jobs["jobs"] if job["name"] == name]
        assert len(matches) == 1 and matches[0]["status"] == "completed" and matches[0]["conclusion"] == "success", "Required source job did not succeed: " + name
        assert str(matches[0]["run_id"]) == str(request["source_run_id"])
    committed = json.loads(subprocess.check_output(["git", "-C", str(repo), "show", request["source_workflow_commit"] + ":tests/phase49/request.json"], text=True))
    assert committed == original, "Original request differs from the measured workflow commit"
    assert precheck["base_sha"] == request["base"] and precheck["request_id"] == request["id"]
    assert precheck["candidate_count"] == len(request["candidates"])
    assert {(item["id"], item["head"]) for item in precheck["candidates"]} == {(item["id"], item["head"]) for item in request["candidates"]}
    assert precheck["eligible"] == [item["candidate"] for item in precheck["candidates"] if not item["skip"]]
    entries = read(ledger)["entries"]
    for item in precheck["eligible"]:
        matches = [entry for entry in entries if str(entry.get("run_id")) == str(request["source_run_id"])
                   and str(entry.get("run_attempt")) == str(request["source_run_attempt"])
                   and entry.get("base_sha") == request["base"] and entry.get("candidate_id") == item["id"] and entry.get("head_sha") == item["head"]]
        assert len(matches) == 1, "Missing or ambiguous original ledger entry: " + item["id"]
    # Keep the original authoritative precheck and original request unchanged.
    # No duplicate candidate measurement or new record-independent call occurs.
    save(out / "resume-request.json", request)
    emit_outputs(request, precheck)


def prepare(repo, out, ledger):
    request = read(repo / "tests/phase49/request.json")
    assert re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}", request["id"])
    assert request["mode"] in ("baseline", "full")
    assert re.fullmatch(r"[0-9a-f]{40}", request["base"])
    assert request["acceptance_policy"] == "flash_and_ram_nonincreasing_at_least_one_decreases"
    assert type(request["auto_integrate"]) is bool
    profiles = ["fast15-v1-gba1-default","fast15-v1-gba2-default","fast15-v1-gba1-none","fast15-v1-gba2-none","fast14-v1-gba1-none"]
    assert request["build_profile"] in profiles
    if request["mode"] == "baseline":
        assert request.get("reference_mode", "exact-local") in ("exact-local", "actions-pinned")
        if request.get("reference_mode") == "actions-pinned":
            assert request["calibration_profiles"] == [request["build_profile"]]
            assert any(type(r.get("actions_flash")) is int and type(r.get("actions_ram")) is int for r in request["calibration_references"])
        assert request["calibration_profiles"] and all(p in profiles for p in request["calibration_profiles"])
        assert len(set(request["calibration_profiles"])) == len(request["calibration_profiles"])
        assert len(request["calibration_references"]) == 2
        for reference in request["calibration_references"]:
            assert re.fullmatch(r"[0-9a-f]{40}", reference["head"])
            assert type(reference["flash"]) is int and type(reference["ram"]) is int
    elif request.get("baseline_mode") == "new-profile":
        # First measurement of the user's precise 14-core profile: no guessed
        # historical size. The pinned base is rebuilt on each worker and
        # checked against the baseline artifact (including Config/HEX hashes).
        assert request["id"] == "phase53-fast14-recheck"
        assert request["build_profile"] == "fast14-v1-gba1-none"
        assert request["base"] == "87397811d24c94e6af8813916482a6b501a47a5c"
        assert all(request.get(k) is None for k in ("expected_base_flash", "expected_base_ram", "expected_hw5_flash", "expected_hw5_ram", "expected_base_hex", "expected_hw5_hex"))
    else:
        assert type(request["expected_base_flash"]) is int and type(request["expected_base_ram"]) is int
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
    if request["mode"] == "baseline":
        precheck = {"base_sha": request["base"], "request_id": request["id"], "candidate_count": 0, "eligible_count": 0, "candidates": [], "eligible": []}
        save(out / "precheck.json", precheck)
    else:
        subprocess.run(["python", str(repo / ".github/scripts/size-candidate-ledger.py"), "precheck", "--repo", str(repo), "--request", str(repo / "tests/phase49/request.json"), "--ledger", str(ledger), "--out", str(out / "precheck.json")], check=True)
        precheck = read(out / "precheck.json")
        features = runpy.run_path(str(Path(__file__).with_name("phase49-features.py")))
        precheck = features["configure"](repo, request, precheck, read(ledger))
        save(out / "precheck.json", precheck)
    save(out / "request.json", request)
    emit_outputs(request, precheck)


def aggregate(repo, out):
    request = read(repo / "tests/phase49/request.json")
    precheck = read(repo / "phase49-precheck/precheck.json")
    report = {"schema": 1, "run_id": os.environ["GITHUB_RUN_ID"], "run_attempt": os.environ["GITHUB_RUN_ATTEMPT"],
              "workflow_commit": os.environ["GITHUB_SHA"], "status": "ok", "request": request, "candidates": []}
    for item in precheck["candidates"]:
        candidate = item["candidate"]
        row = {"candidate": candidate, "status": "duplicate_skipped" if item["status"] == "duplicate" else "missing", "results": []}
        path = repo / "phase49-candidates" / ("phase49-candidate-" + candidate["id"]) / "results.json"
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
    lines = [f"# {request['id']} independent FAST measurements", "", "Base: `" + request["base"] + "`.", "", "| Candidate | HW3 Flash B | HW3 RAM B | HW5 Flash B | HW5 RAM B | HW3 guard | HW5 guard | Status |", "| --- | ---: | ---: | ---: | ---: | --- | --- | --- |"]
    for row in report["candidates"]:
        lines.append("| {id} | {flash} | {ram} | {flash5} | {ram5} | {guard} | {guard5} | {status} |".format(id=row["candidate"]["id"], flash=row.get("flash_delta", ""), ram=row.get("ram_delta", ""), flash5=row.get("hw5_flash_delta", ""), ram5=row.get("hw5_ram_delta", ""), guard5=(row.get("hw5_guard") or {}).get("status", ""), guard=(row.get("speed_guard") or {}).get("status", ""), status=row["status"]))
    lines += ["", "## Independent optional-feature measurements", "", "| Candidate | Profile | Board | Flash B | RAM B | Guard |", "| --- | --- | --- | ---: | ---: | --- |"]
    for row in report["candidates"]:
        for feature in row.get("feature_measurements", []):
            lines.append("| {id} | {profile} | {board} | {flash} | {ram} | {guard} |".format(id=row["candidate"]["id"], profile=feature["feature_profile"], board=feature["board"], flash=feature["flash_delta"], ram=feature["ram_delta"], guard=feature["guard"]["status"]))
    (out / "results.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("prepare", "aggregate", "resume"))
    parser.add_argument("--repo", type=Path, default=Path.cwd())
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("--ledger", type=Path)
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    if args.command == "resume":
        resume(args.repo, args.out, args.ledger)
    elif args.command == "prepare":
        prepare(args.repo, args.out, args.ledger)
    else:
        aggregate(args.repo, args.out)


if __name__ == "__main__":
    main()
