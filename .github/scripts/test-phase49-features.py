#!/usr/bin/env python3
import runpy
import unittest
from pathlib import Path

F = runpy.run_path(str(Path(__file__).with_name("phase49-features.py")))

class FeatureTests(unittest.TestCase):
    def test_nested_flash_and_disabled_core(self):
        rows = list(F["positive_guards"](["#ifdef ENABLE_MD", "#if defined(ENABLE_FLASH)", "test", "#else", "test2", "#endif", "#endif"]))
        self.assertEqual(rows[2], {"MD", "FLASH"})
        self.assertEqual(rows[4], {"MD"})
        self.assertEqual(F["profile_name"](rows[2]), "extra-FLASH-GBX-MD")

    def test_dependency_and_normal_profile(self):
        self.assertEqual(F["profile_name"]({"SFM", "FLASH"}), "extra-FLASH-GBX-SFM-SNES")
        self.assertEqual(F["validate_profile"]("extra-FLASH-GBX-SFM-SNES"), "extra-FLASH-GBX-SFM-SNES")
        with self.assertRaises(ValueError):
            F["validate_profile"]("extra-MD")

    def test_disabled_core_and_negative(self):
        rows = list(F["positive_guards"](["#ifdef ENABLE_C64", "x", "#if !defined(ENABLE_FLASH)", "y", "#endif", "#endif"]))
        self.assertEqual(rows[3], {"C64"})
        self.assertEqual(F["profile_name"](rows[3]), "extra-C64-GBX")

if __name__ == "__main__":
    unittest.main()
