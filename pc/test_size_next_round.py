import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


script = Path(__file__).resolve().parents[1] / ".github/scripts/size-next-round.py"
spec = importlib.util.spec_from_file_location("size_next_round", script)
brief = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = brief
spec.loader.exec_module(brief)


class BriefTests(unittest.TestCase):
    def test_repeated_selector_can_be_inlined(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "Test.ino").write_text(
                "void choose() {\n" + "".join(f"  if (field == {n}) step();\n" for n in (0, 1, 2, 0, 1, 2)) + "}\n"
                "void unused() {\n  draw();\n  show();\n}\n"
            )
            (root / "auto-base-disassembly.txt").write_text("00000010 <choose()::__c>:\n00000020 <step()>:\n")
            (root / "auto-base-nm.txt").write_text("label t 16 6\nstep t 32 18\n")
            linked = brief.elf_functions(root, "auto-base")
            self.assertEqual(linked["choose"], {"local": True})
            self.assertEqual(linked["step"]["sizes"], {18})
            groups = brief.find_leads(root, linked)
            self.assertEqual([s.line for s in groups[0][0][2]], list(range(2, 8)))
            self.assertEqual([name for name, _ in brief.bodies(root, linked)], ["choose"])

    def test_current_outcome_overlays_only_matching_attempt(self):
        common = dict(run_id="42", head_sha="abc", files=["Cart_Reader/Test.ino"], functions=["choose"])
        rows = [dict(common, run_attempt="1"), dict(common, run_attempt="2")]
        result = {"run_id": "42", "run_attempt": "2", "candidates": [
            dict(head="abc", decision="adopted", incremental_delta=-8, incremental_ram_delta=0)
        ]}
        old, new = brief.history_index(rows, result)["Cart_Reader/Test.ino", "choose"]
        self.assertNotIn("integration_decision", old)
        self.assertEqual((new["integration_flash_delta"], new["integration_ram_delta"]), (-8, 0))

    def test_baseline_replay_excludes_future_and_rejects_dirty_firmware(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            firmware = root / "Cart_Reader"
            firmware.mkdir()
            source = firmware / "Test.ino"
            source.write_text("void choose() {\n  draw();\n  show();\n}\n")
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            brief.git(root, "add", "Cart_Reader")
            brief.git(root, "-c", "user.name=Test", "-c", "user.email=test@example.org", "commit", "-qm", "fixture")
            sha = brief.git(root, "rev-parse", "HEAD")
            for prefix in ("auto-base", "auto-final"):
                (root / f"{prefix}-nm.txt").write_text("choose t 16 8\n")
                (root / f"{prefix}-disassembly.txt").write_text("00000010 <choose()>:\n")
                (root / f"{prefix}-elf-analysis.json").write_text(json.dumps({"top_ram_symbols": [], "top_flash_symbols": []}))
                (root / f"{prefix}-duplicates.json").write_text("[]")
            result = dict(status="measured", base=sha, firmware_commit=sha, baseline={"flash": 8, "ram": 0},
                          final={"flash": 6, "ram": 0}, run_id="5", run_attempt="1", candidates=[])
            rows = {"entries": [dict(run_id=r, run_attempt="1") for r in ("4", "5", "6")]}
            self.assertIn("台帳は1件", brief.render(root, root, "auto-base", rows, result))
            self.assertIn("台帳は2件", brief.render(root, root, "auto-final", rows, result))
            source.write_text("void changed() {}\n")
            with self.assertRaisesRegex(ValueError, "differ"):
                brief.render(root, root, "auto-final", rows, result)


if __name__ == "__main__":
    unittest.main()
