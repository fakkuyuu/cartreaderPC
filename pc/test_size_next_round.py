import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


script = Path(__file__).resolve().parents[1] / ".github/scripts/size-next-round.py"
sys.path.insert(0, str(script.parent))
from size_avr_patterns import Instruction, Routine, load_elf, normalized_matches, saved_pairs, signature, windows
from size_opportunities import (Function, Site, call_parts, reuse_leads,
                                source_functions, source_leads, table_leads)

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
            routines, local, symbols = load_elf(root, "auto-base")
            self.assertEqual(local, {"choose"})
            self.assertEqual(routines[32].size, 18)
            _, funcs = source_functions(root, routines, local)
            self.assertEqual([f.name for f in funcs], ["choose"])
            leads = list(source_leads(funcs[0], symbols))
            self.assertEqual(leads[0].kind, "反復分岐")
            self.assertEqual({r.line for r in leads[0].sites}, {2, 3, 4, 5})

    def test_register_normalization_and_boundaries(self):
        def code(a, b):
            ops = [("mov", f"{a}, {b}"), ("eor", f"{a}, {b}"), ("lsr", a), ("ror", b)] * 3
            return [Instruction(2*i, 2, op, args) for i, (op, args) in enumerate(ops)]
        old, renamed = code("r18", "r19"), code("r22", "r23")
        self.assertEqual(signature(old), signature(renamed))
        self.assertNotEqual(signature(old), signature(code("r2", "r3")))
        self.assertNotEqual(signature(old), signature(code("r22", "r21")))
        a = Routine("a", 0, 24, old)
        b = Routine("b", 50, 24, [Instruction(i.addr+50, i.size, i.op, i.args) for i in renamed])
        self.assertTrue(normalized_matches([a, b]))
        self.assertNotEqual(signature([Instruction(0, 2, "ldi", "r20, 0x01")]),
                            signature([Instruction(0, 2, "ldi", "r20, 0x02")]))
        a.entries.add(8)
        self.assertFalse(list(windows(a, (12,))))
        for op in ("out", "brne", "sbrc", "nop", "call"):
            a.code = old[:4]+[Instruction(8, 2, op, "r18")]+old[5:]
            self.assertFalse(list(windows(a, (12,))))

    def test_table_decomposition_checks_every_entry(self):
        values = [i ^ (i << 9) for i in range(128)]
        def detect(values):
            decl = "static const uint32_t table[] PROGMEM = {" + ",".join(map(str, values)) + "};"
            return [c for c in table_leads({"table.ino": decl}, {"table": ("t", 0, 512)}) if "XOR" in c.title]
        self.assertIn("416 B", detect(values)[0].estimate)
        values[119] ^= 1
        self.assertEqual(detect(values), [])

    def test_count_crc_only_for_mutated_scalar_inside_loop(self):
        def detect(lines):
            site = Site("Test.ino", "demo", 1, "void demo() {")
            f = Function("demo", "", site, [Site(site.path, site.name, n, s) for n,s in enumerate(lines,2)],
                         [], "test")
            return list(source_leads(f, {"state": ("b", 100, 4), "buf": ("b", 120, 512)}))
        self.assertFalse(detect(["for (int i=0;i<3;i++) {", "v = updateCRC(buf, n, v);", "}", "UPDATE_CRC(state, v);"]))
        self.assertEqual(detect(["for (int i=0;i<3;i++) {", "UPDATE_CRC(state, buf[i]);", "}"])[0].kind, "ループ内の静的状態")
        self.assertFalse(detect(["for(uint8_t i=0;i<4;i++) {", "print(buf[i]);", "}", "v >>= 8;"]))

    def test_stack_pairs_require_matching_epilogue(self):
        code = [Instruction(i*2,2,op,arg) for i,(op,arg) in enumerate([
            ("push","r14"), ("push","r15"), ("pop","r15"), ("pop","r14"), ("ret","")])]
        r = Routine("worker", 0, 10, code)
        self.assertEqual(saved_pairs(r), ["r14","r15"])
        r.code = [*code[:3], Instruction(6,2,"pop","r16"), code[-1]]
        self.assertFalse(saved_pairs(r))

    def test_reuse_requires_linked_whole_body_and_consistent_argument(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root/"Test.ino").write_text(
                "void helper(byte x) {\n  begin();\n  print(x);\n  finish(x);\n}\n"
                "void good() {\n  begin();\n  print(count);\n  finish(count);\n}\n"
                "void wrong() {\n  begin();\n  print(count);\n  finish(other);\n}\n")
            routines = {a: Routine(n,a,20) for a,n in enumerate(("helper","good","wrong"))}
            _, funcs = source_functions(root, routines, set())
            hits = list(reuse_leads(funcs))
            self.assertEqual([s.name for s in hits[0].sites], ["helper","good"])
            _, funcs = source_functions(root, {1:routines[1],2:routines[2]}, {"helper"})
            self.assertEqual(list(reuse_leads(funcs)), [])

    def test_calls_preserve_string_arguments(self):
        def args(code):
            return call_parts(Site("x", "f", 1, code))[1]
        self.assertNotEqual(args('print("Press A");'), args('print("PressA");'))
        self.assertEqual(args('show( value , 1 );'), args("show(value,1);"))

    def test_single_line_loop_ends_at_its_own_closing_brace(self):
        row = Site("x", "f", 1, "for(uint8_t i=0;i<4;i++) { print(buf[i]); } v >>= 8;")
        f = Function("f", "", row, [row], [], "test")
        self.assertFalse(list(source_leads(f, {})))

    def test_table_symbol_scope_and_ambiguous_names(self):
        values = ",".join(str(i ^ (i << 8)) for i in range(64))
        text = {"Cart_Reader/Test.cpp": "const uint16_t lut[64] PROGMEM={"+values+"};"}
        symbols = {"_ZN2NSL3lutE": ("t", 200, 128)}
        self.assertIn("XOR", list(table_leads(text, symbols))[0].title)
        symbols["_ZL3lut"] = ("t", 100, 128)
        self.assertFalse(list(table_leads(text, symbols)))

    def test_failed_trial_symbol_evidence_is_scoped_to_run_and_head(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            reports = root / "size-measurements"
            reports.mkdir()
            result = dict(id="roundX", run_id="5", run_attempt="1", start="request", candidates=[
                dict(id="bad", head="badsha", decision="rejected", independent_delta=24, independent_ram_delta=0)])
            candidate = {"request": {"head": "badsha"}, "results": [{"status": "ok", "commit": "badsha",
                         "elf_analysis": {"largest_increases": [{"name": "newHelper", "before": 0, "after": 32, "kind": "t"}]}}]}
            doc = dict(run_id="5", run_attempt="1", workflow_commit="request", candidates=[candidate])
            (reports/"roundX-5-1.json").write_text(json.dumps(doc))
            brief.git(root, "add", "size-measurements")
            brief.git(root, "-c", "user.name=Test", "-c", "user.email=test@example.org", "commit", "-qm", "report")
            brief.git(root, "update-ref", "refs/remotes/origin/experiment/size-measurement-results", "HEAD")
            self.assertIn("newHelper", "\n".join(brief.recent_outcomes(root, result)))
            result["start"] = "different"
            self.assertNotIn("newHelper", "\n".join(brief.recent_outcomes(root, result)))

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
