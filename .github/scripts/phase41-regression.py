#!/usr/bin/env python3
"""Run existing PC tests independently and reject any newly failing test IDs."""
from __future__ import annotations
import argparse
import json
import os
import subprocess
import sys
import unittest
from pathlib import Path


def save(path, value):
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")


def suite(source, output):
    os.chdir(source)
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.discover(str(source / "pc"), pattern="test_*.py"))
    report = {"tests_run": result.testsRun, "failures": sorted(test.id() for test, _ in result.failures),
              "errors": sorted(test.id() for test, _ in result.errors), "skipped": sorted(test.id() for test, _ in result.skipped),
              "unexpected_successes": sorted(test.id() for test in result.unexpectedSuccesses)}
    save(output, report)


def compare(repo, manifest, output):
    data = json.loads(manifest.read_text(encoding="utf-8-sig"))
    output.mkdir(parents=True, exist_ok=True)
    reports = {}
    for label, commit in (("base", data["base"]), ("final", data["commit"])):
        source = output / (label + "-source")
        subprocess.run(["git", "-C", str(repo), "worktree", "add", "--detach", str(source), commit], check=True)
        report_path = output / (label + ".json")
        with (output / (label + ".log")).open("w", encoding="utf-8") as log:
            subprocess.run([sys.executable, str(Path(__file__).resolve()), "suite", "--source", str(source), "--output", str(report_path)], stdout=log, stderr=subprocess.STDOUT, check=True)
        reports[label] = json.loads(report_path.read_text())
    before, after = reports["base"], reports["final"]
    # Keep failure and error categories separate: an existing assertion failure
    # must not conceal a new import/runtime error in the same test ID.
    new_failures = {key: sorted(set(after[key]) - set(before[key])) for key in ("failures", "errors", "unexpected_successes")}
    unchanged_count = before["tests_run"] == after["tests_run"]
    new_skips = sorted(set(after["skipped"]) - set(before["skipped"]))
    report = {"status": "ok" if unchanged_count and not any(new_failures.values()) and not new_skips else "regression", "base": before, "final": after,
              "new_failures": new_failures, "new_skips": new_skips, "note": "Existing baseline failures remain explicit; parity is not an all-tests-pass claim."}
    save(output / "regression.json", report)
    print(json.dumps(report, indent=2))
    if report["status"] != "ok":
        raise SystemExit(1)
    # Existing host tests for the protected SD paths. These test API/CRC behavior,
    # not physical SPI timing or the user's actual hardware.
    final = output / "final-source"
    tests = ("test_sd_log_bulk", "test_sd_progress_panel", "test_sd_dump_directory", "test_sd_rom_write_scope", "test_sd_fastcrc_shared", "test_sd_fastcrc_tight_guard", "test_sd_rom_pair_pipeline", "test_phase35_sd_buffer_and_retry")
    cpp = []
    for name in tests:
        binary = output / name
        subprocess.run(["g++", "-std=c++11", "-O2", "-Wall", "-Wextra", "-Werror", "-I" + str(final / "Cart_Reader"), str(final / "pc" / (name + ".cpp")), "-o", str(binary)], check=True)
        run = subprocess.run([str(binary)], check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        cpp.append({"test": name, "output": run.stdout.strip(), "status": "ok"})
    save(output / "host-cpp.json", cpp)
    print(json.dumps(cpp, indent=2))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=("suite", "compare"))
    parser.add_argument("--source", type=Path)
    parser.add_argument("--repo", type=Path)
    parser.add_argument("--manifest", type=Path)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if args.command == "suite":
        suite(args.source.resolve(), args.output.resolve())
    else:
        compare(args.repo.resolve(), args.manifest.resolve(), args.output.resolve())


if __name__ == "__main__":
    main()
