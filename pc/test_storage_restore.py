"""Exercise actual GUI storage handlers without serial hardware."""
import ast
import json
from pathlib import Path
import queue
import tempfile
from types import SimpleNamespace
import unittest
from power_on_dump import PowerOnDump


class Value:
    def __init__(self, value):
        self.value = value
    def get(self):
        return self.value
    def set(self, value):
        self.value = value


class RestoreTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tree = ast.parse(Path(__file__).with_name("cartreader_pc.py").read_text(encoding="utf-8"))

    def setUp(self):
        self.sent = []
        settings_dir = tempfile.TemporaryDirectory()
        self.addCleanup(settings_dir.cleanup)
        self.ns = {
            "json": json, "UI_SETTINGS_FILE": Path(settings_dir.name) / "ui_settings.json",
            "ui_settings": {},
            "power_on": PowerOnDump({}),
            "power_on_guard": {"reset": False, "benchmark": False},
            "benchmark": {"index": None}, "menu_navigation": {},
            "storage_current": {"mode": "PC", "pending": None, "desired": "PC"},
            "storage_mode": Value(""), "transfer_speed": Value("転送: 待機"),
            "input_ready": Value(False), "input_mode": Value("menu"),
            "storage_widgets": {}, "reset_capability": {},
            "connection_state": Value("接続済み"),
            "connection_session": {"ever_connected": True},
            "set_connection_state": lambda value: None,
            "reset_dump_result": lambda: None, "inbox": queue.Queue(),
        }
        def send_key(code):
            if self.ns["input_ready"].get():
                self.sent.append(code)
                self.ns["input_ready"].set(False)
        self.ns["send_key"] = send_key
        for name in ("load_ui_settings", "save_ui_settings", "initial_storage_state",
                     "set_storage_state", "choose_storage", "power_on_poll"):
            node = next(n for n in ast.walk(self.tree) if isinstance(n, ast.FunctionDef) and n.name == name)
            exec(compile(ast.Module(body=[node], type_ignores=[]), name, "exec"), self.ns)

    def branch(self, predicate):
        node = next(n for n in ast.walk(self.tree) if isinstance(n, ast.If) and predicate(ast.unparse(n.test)))
        if eval(compile(ast.Expression(node.test), "condition", "eval"), self.ns):
            exec(compile(ast.Module(body=node.body, type_ignores=[]), "handler", "exec"), self.ns)

    def connected(self):
        self.ns["line"] = "[Connected: CRPC v1 / 250000 baud]"
        self.branch(lambda test: test == "line.startswith('[Connected:')")

    def report(self, mode):
        import re
        self.ns["storage_match"] = re.match("(PC|SD)", mode)
        self.branch(lambda test: test == "storage_match")

    def ready(self):
        self.ns["input_ready"].set(True)
        self.branch(lambda test: test == "storage_current['pending'] and input_mode.get() == 'menu'")

    def restart_tool(self):
        self.ns["ui_settings"] = self.ns["load_ui_settings"]()
        self.ns["storage_current"] = self.ns["initial_storage_state"](self.ns["ui_settings"])
        self.ns["input_ready"].set(False)
        self.sent.clear()

    def test_sd_preference_survives_tool_restart(self):
        self.ns["ui_settings"]["language"] = "Japanese"
        self.ns["choose_storage"]("I")
        self.assertEqual(self.ns["load_ui_settings"](),
                         {"language": "Japanese", "storage_mode": "SD"})
        self.restart_tool()
        self.assertEqual(self.ns["storage_current"],
                         {"mode": "PC", "pending": "SD", "desired": "SD"})
        self.connected()
        self.report("PC")
        self.ready()
        self.assertEqual(self.sent, ["I"])
        self.assertEqual(self.ns["storage_current"]["mode"], "PC")
        self.report("SD")
        self.ready()
        self.assertEqual(self.ns["storage_current"]["mode"], "SD")
        self.assertEqual(self.sent, ["I"])

    def test_pc_preference_overrides_saved_sd_on_restart(self):
        self.ns["choose_storage"]("I")
        self.ns["choose_storage"]("J")
        self.restart_tool()
        self.connected()
        self.ready()
        self.assertEqual(self.sent, [])
        self.assertEqual(self.ns["storage_current"],
                         {"mode": "PC", "pending": None, "desired": "PC"})

    def test_missing_and_invalid_saved_storage_defaults_to_pc(self):
        for settings in ({}, {"storage_mode": None}, {"storage_mode": "sd"},
                         {"storage_mode": "unknown"}, {"storage_mode": []},
                         {"storage_mode": 0}):
            with self.subTest(settings=settings):
                self.ns["save_ui_settings"](settings)
                self.restart_tool()
                self.assertEqual(self.ns["storage_current"],
                                 {"mode": "PC", "pending": None, "desired": "PC"})

    def test_failed_restore_preserves_preference_without_pc_bootdump(self):
        self.ns["choose_storage"]("I")
        self.restart_tool()
        self.ns["power_on"] = PowerOnDump({"power_on_dump_enabled": True})
        self.connected()
        self.ready()
        self.report("PC")
        self.ready()
        self.ns["worker"] = SimpleNamespace(is_alive=lambda: True)
        self.ns["batch"] = SimpleNamespace(active=False)
        self.ns["sd_browser"] = {"busy": False}
        self.ns["power_on_poll"]()
        self.assertFalse(self.ns["power_on"].pending)
        self.assertEqual(self.ns["load_ui_settings"]()["storage_mode"], "SD")
        self.assertEqual(self.sent, ["I"])

    def test_sd_restored_after_reset_not_assumed_active_before_confirmation(self):
        self.ns["input_ready"].set(True)
        self.ns["choose_storage"]("I")
        self.report("SD")
        self.assertEqual(self.ns["storage_current"]["desired"], "SD")
        self.connected()
        self.assertEqual(self.ns["storage_current"]["mode"], "PC")
        self.assertEqual(self.ns["storage_current"]["pending"], "SD")
        self.ready()
        self.assertEqual(self.sent, ["I", "I"])
        self.assertFalse(self.ns["input_ready"].get())
        self.report("SD")
        self.assertEqual(self.ns["storage_current"]["mode"], "SD")
        self.assertIsNone(self.ns["storage_current"]["pending"])
        self.ready()
        self.assertEqual(self.sent, ["I", "I"])

    def test_pc_default_does_not_send_restore(self):
        self.connected()
        self.ready()
        self.assertEqual(self.sent, [])

    def test_disconnected_sd_selection_survives_initial_pc_report(self):
        self.ns["choose_storage"]("I")
        self.connected()
        self.report("PC")
        self.assertEqual(self.ns["storage_current"]["pending"], "SD")
        self.ready()
        self.assertEqual(self.sent, ["I"])

    def test_latest_pc_selection_overrides_previous_sd(self):
        self.ns["choose_storage"]("I")
        self.ns["choose_storage"]("J")
        self.connected()
        self.ready()
        self.assertEqual(self.sent, [])
        self.assertEqual(self.ns["storage_current"]["desired"], "PC")

    def test_repeated_reset_keeps_sd_intent(self):
        self.ns["choose_storage"]("I")
        for _ in range(3):
            self.connected()
            self.ready()
            self.report("SD")
        self.assertEqual(self.sent, ["I"] * 3)

    def test_failed_sd_restore_does_not_claim_sd_active_or_loop(self):
        self.ns["choose_storage"]("I")
        self.connected()
        self.ready()
        self.report("PC")
        self.ready()
        self.assertEqual(self.sent, ["I"])
        self.assertEqual(self.ns["storage_current"]["mode"], "PC")
        self.assertEqual(self.ns["storage_current"]["desired"], "SD")
