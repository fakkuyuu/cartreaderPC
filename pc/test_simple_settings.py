"""Regression tests for the Fast14 host defaults, using only simulated ports."""
import io
import json
from pathlib import Path
import struct
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

import cartreader_pc as app
from protocol import ProtocolError, receive
from test_n64_retry import FakeClock, FakeWire, FakeEvent


class SettingsTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        paths = patch.multiple(app, BASE=self.root, UI_SETTINGS_FILE=self.root / "settings.json")
        paths.start()
        self.addCleanup(paths.stop)

    def test_fresh_install_only_creates_one_settings_file(self):
        app.ensure_settings()
        self.assertEqual(list(self.root.glob("*.json")), [app.UI_SETTINGS_FILE])
        self.assertIs(app.load_ui_settings()["auto_connect"], False)

    def test_migration_is_one_time_and_ignores_baud_history(self):
        preferences = dict(language="Japanese", storage_mode="SD", power_on_dump_enabled=True,
                           output_directory="D:/out", sd_sort_reverse=True)
        (self.root / "ui_settings.json").write_text(json.dumps(preferences))
        (self.root / "baud_profiles.json").write_text("invalid")
        (self.root / "transfer_settings.json").write_text('{"block_size":1024}')
        app.ensure_settings()
        self.assertEqual(app.load_ui_settings(), dict(preferences, auto_connect=False))
        updated = dict(preferences, auto_connect=True, storage_mode="PC")
        app.save_ui_settings(updated)
        app.ensure_settings()
        self.assertEqual(app.load_ui_settings(), updated)

    def test_port_selection_does_not_guess(self):
        item = SimpleNamespace(device="COM5", vid=6790, pid=29987, location="1-7", serial_number=None)
        identity = app.reader_identity(item)
        self.assertIsNone(app.known_port([item], None))
        self.assertIsNone(app.known_port([item, item], identity))
        item.device = "COM7"
        self.assertEqual(app.known_port([item], identity), "COM7")
        item.location = "1-2"
        self.assertIsNone(app.known_port([item], identity))
        item.serial_number = "unit-1"
        identity = app.reader_identity(item)
        item.location = "1-5"
        self.assertEqual(app.known_port([item], identity), "COM7")
        item.vid = None
        self.assertIsNone(app.reader_identity(item))


class NegotiationTests(unittest.TestCase):
    def setUp(self):
        self.store = SimpleNamespace(handles={5: {"write": True, "file": io.BytesIO()}})

    def offer(self, mode, length=8192):
        return app.retry_offer(struct.pack("<BIB", 5, length, mode), self.store.handles)

    def test_approved_modes_without_profile(self):
        for mode, label, blocks in [(0, "GBA", 16), (11, "SNES", 16), (14, "MD", 16),
                                    (15, "N64", 16), (20, "GBA", 512), (39, "GBA", 1024),
                                    (46, "MD", 128), (48, "SNES", 1024), (50, "MD", 128),
                                    (51, "N64", 1024)]:
            with self.subTest(mode=mode):
                offer = self.offer(mode)
                self.assertEqual((offer["label"], offer["block_size"], offer["window"]),
                                 (label, 512, blocks))
                self.assertEqual(offer["completion_handshake"], label == "N64")
                self.assertEqual(offer["short_header"], mode in (39, 46, 48, 50, 51))
                self.assertTrue(offer["fallback_before_payload"])

    def test_reject_bad_or_unsupported_offers(self):
        for mode in (1, 12, 13, 21, 26, 30, 34, 36, 41, 45, 49, 52, 255):
            self.assertIsNone(self.offer(mode))
        self.assertIsNone(app.retry_offer(b"", self.store.handles))
        for length in (0, 1025, 64 << 20):
            self.assertIsNone(self.offer(39, length))
        self.assertIsNotNone(self.offer(51, 64 << 20))
        self.store.handles[5]["file"].write(b"x")
        self.assertIsNone(self.offer(39))

    def run_offer(self, wire, mode=14):
        with patch("gba_retry.time.monotonic", FakeClock().monotonic), patch("gba_retry.time.sleep"):
            return app.serve_retry(wire, self.store, 20, struct.pack("<BIB", 5, 8192, mode),
                                   lambda _: None, FakeEvent(), None)

    def test_no_ready_ack_does_not_demote_next_dump(self):
        wire = FakeWire()
        for _ in range(2):
            self.assertTrue(self.run_offer(wire))
            self.assertEqual(wire.baudrate, 1_000_000)
            self.assertEqual(receive(io.BytesIO(wire.writes[-1])), (158, 20, b"\0\x09"))
        self.assertEqual(len(wire.writes), 2)
        self.assertEqual(self.store.handles[5]["file"].getvalue(), b"")

    def test_driver_refusal_returns_to_control_baud(self):
        class Reject2M(FakeWire):
            def __setattr__(self, name, value):
                if name == "baudrate" and value == 2_000_000:
                    raise ValueError("unsupported baud")
                super().__setattr__(name, value)
        wire = Reject2M()
        wire.baudrate = 500_000
        self.assertTrue(self.run_offer(wire))
        self.assertEqual(wire.baudrate, 500_000)
        self.assertEqual(len(wire.writes), 1)

    def test_midstream_failure_is_not_replayed(self):
        wire = FakeWire()
        with patch("gba_retry.receive_dump", side_effect=ProtocolError("lost ACK")):
            with self.assertRaises(ProtocolError):
                self.run_offer(wire)
        self.assertEqual(len(wire.writes), 1)
