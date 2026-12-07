#!/usr/bin/env python3
"""Exercise saved-run provenance without rebuilding or writing ledger entries."""
from __future__ import annotations
import copy
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

SPEC = importlib.util.spec_from_file_location("phase41_request", Path(__file__).with_name("phase41-request.py"))
REQUEST = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(REQUEST)


class ResumeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.repo = Path(self.temp.name)
        self.out = self.repo / "saved"
        self.ledger = self.repo / "ledger.json"
        self.request_path = self.repo / "tests/phase41/request.json"
        self.original = {"id": "phase41", "mode": "full", "base": "a" * 40, "auto_integrate": False,
                         "acceptance_policy": "flash_and_ram_nonincreasing_at_least_one_decreases",
                         "expected_base_flash": 193872, "expected_base_ram": 4934,
                         "candidates": [{"id": "fixture", "head": "b" * 40, "reviewed": True}]}
        REQUEST.save(self.request_path, self.original)
        subprocess.run(["git", "init", "--quiet", str(self.repo)], check=True)
        self.git("add", "tests/phase41/request.json")
        self.git("-c", "user.name=Resume Test", "-c", "user.email=resume@example.invalid", "commit", "--quiet", "-m", "Measured request")
        self.sha = self.git("rev-parse", "HEAD").strip()
        self.current = {**copy.deepcopy(self.original), "mode": "resume", "auto_integrate": True,
                        "source_run_id": "123", "source_run_attempt": "1", "source_workflow_commit": self.sha}
        REQUEST.save(self.request_path, self.current)
        REQUEST.save(self.out / "request.json", self.original)
        candidate = {**self.original["candidates"][0], "skip": False, "precheck_status": "new"}
        self.precheck = {"base_sha": self.original["base"], "request_id": "phase41", "candidate_count": 1,
                         "candidates": [{"id": "fixture", "head": "b" * 40, "skip": False, "candidate": candidate}], "eligible": [candidate]}
        REQUEST.save(self.out / "precheck.json", self.precheck)
        self.execution = {"id": 123, "run_attempt": 1, "head_sha": self.sha, "path": ".github/workflows/phase41-size.yml",
                          "head_branch": "experiment/speed-standalone-sd-phase41-actions", "status": "completed", "conclusion": "success"}
        REQUEST.save(self.out / "source-run.json", self.execution)
        self.jobs = {"total_count": 3, "jobs": [{"name": name, "run_id": 123, "status": "completed", "conclusion": "success"}
                                               for name in ("prepare", "baseline", "aggregate")]}
        REQUEST.save(self.out / "source-jobs.json", self.jobs)
        REQUEST.save(self.ledger, {"entries": [{"run_id": "123", "run_attempt": "1", "base_sha": "a" * 40,
                                               "candidate_id": "fixture", "head_sha": "b" * 40}]})
        self.output = self.repo / "github-output"
        env = {"GITHUB_OUTPUT": str(self.output), "GITHUB_RUN_ID": "456", "GITHUB_RUN_ATTEMPT": "1", "GITHUB_SHA": "c" * 40}
        self.environment = patch.dict(os.environ, env)
        self.environment.start()
        self.addCleanup(self.environment.stop)

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.repo), *args], text=True)

    def resume(self):
        REQUEST.resume(self.repo, self.out, self.ledger)

    def test_valid_resume_preserves_measurement_inputs_and_ledger(self):
        paths = [self.out / "request.json", self.out / "precheck.json", self.ledger]
        before = {path: path.read_bytes() for path in paths}
        self.resume()
        self.assertEqual(before, {path: path.read_bytes() for path in paths})
        self.assertEqual(REQUEST.read(self.out / "resume-request.json"), self.current)
        self.assertIn("source_run_id=123\n", self.output.read_text())
        self.assertIn("count=1\n", self.output.read_text())

    def test_changed_candidate_cannot_reuse_measurement(self):
        self.current["candidates"][0]["head"] = "d" * 40
        REQUEST.save(self.request_path, self.current)
        with self.assertRaisesRegex(AssertionError, "measured request field: candidates"):
            self.resume()

    def test_failed_candidate_job_does_not_discard_valid_saved_results(self):
        self.execution["conclusion"] = "failure"
        REQUEST.save(self.out / "source-run.json", self.execution)
        self.jobs["total_count"] += 1
        self.jobs["jobs"].append({"name": "measure (failed-candidate)", "run_id": 123, "status": "completed", "conclusion": "failure"})
        REQUEST.save(self.out / "source-jobs.json", self.jobs)
        self.resume()
        self.assertTrue((self.out / "resume-request.json").is_file())

    def test_failed_aggregate_cannot_resume_without_completed_ledger_write(self):
        self.jobs["jobs"][2]["conclusion"] = "failure"
        REQUEST.save(self.out / "source-jobs.json", self.jobs)
        with self.assertRaisesRegex(AssertionError, "Required source job did not succeed: aggregate"):
            self.resume()

    def test_wrong_run_attempt_is_rejected(self):
        self.execution["run_attempt"] = 2
        REQUEST.save(self.out / "source-run.json", self.execution)
        with self.assertRaises(AssertionError):
            self.resume()

    def test_other_workflow_is_rejected(self):
        self.execution["path"] = ".github/workflows/other.yml"
        REQUEST.save(self.out / "source-run.json", self.execution)
        with self.assertRaises(AssertionError):
            self.resume()

    def test_modified_original_request_is_rejected(self):
        REQUEST.save(self.out / "request.json", {**self.original, "uncommitted": True})
        with self.assertRaisesRegex(AssertionError, "measured workflow commit"):
            self.resume()

    def test_missing_ledger_entry_is_rejected(self):
        REQUEST.save(self.ledger, {"entries": []})
        with self.assertRaisesRegex(AssertionError, "ledger entry"):
            self.resume()

    def test_skipped_candidate_cannot_be_added_to_eligible(self):
        self.precheck["candidates"][0]["skip"] = True
        REQUEST.save(self.out / "precheck.json", self.precheck)
        with self.assertRaises(AssertionError):
            self.resume()


if __name__ == "__main__":
    unittest.main()
