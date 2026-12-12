"""No native DLL is required for the receiver/capture regression tests."""
import base64
import binascii
from hashlib import sha256
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import gba_crc_repair as repair
from gba_repair_capture import RepairCapture
from gba_retry import receive_dump, retry_reply
from replay_gba_double_loss import replay
from test_2m_boundary import Event, Store, frame
from test_gba_crc_repair import ControlWire, short_inline_frame


def payload(index):
    return b"".join(sha256(struct.pack("<IH", index, k)).digest()
                    for k in range(16))


class CaptureTests(unittest.TestCase):
    def test_failed_span_capture_does_not_change_retry_or_written_data(self):
        data = [payload(i) for i in range(3)]
        damaged = short_inline_frame(1, 0, data[1])
        damaged = damaged[:40] + damaged[41:200] + damaged[201:]
        initial = short_inline_frame(0, 0, data[0]) + damaged
        initial += short_inline_frame(2, 0, data[2]) + short_inline_frame(0, 0)
        retry = short_inline_frame(1, 1, data[1]) + short_inline_frame(0, 1)
        finish = b"GB2F" + struct.pack("<H", binascii.crc_hqx(b"GB2F", 0xffff))
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "test.repaircapture.json"
            outcomes = []
            for capture_path in (None, path):
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [initial, retry, finish], control_size=132)
                store = Store()
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, len(data)*512,
                        lambda _: None, Event(), None, block_size=512, window=1024,
                        compact=True, crc_repair=True, inline_crc=True,
                        fast_handoff=True, short_header=True, repair_capture_path=capture_path)
                outcomes.append((retries, wire.writes, store.contents))
            self.assertEqual(outcomes[0], outcomes[1])
            self.assertEqual(outcomes[0][0], 1)
            self.assertEqual(outcomes[0][1], [retry_reply(255, 0, 128),
                              retry_reply(0, 2, 128), retry_reply(1, 0, 128)])
            self.assertEqual(outcomes[0][2], {i*512: value for i,value in enumerate(data)})
            report = json.loads(path.read_text())
            self.assertEqual(report["retry_requests"], 1)
            self.assertEqual(report["uncaptured"], 0)
            self.assertEqual(len(report["records"]), 1)
            record = report["records"][0]
            self.assertEqual(record["missing"], [1])
            self.assertEqual(record["positions"], [1])
            self.assertEqual(base64.b64decode(record["raw"]), damaged)
            self.assertEqual(base64.b64decode(record["reference"][0]), data[1])

            # Mock only the C solver result; replay still parses raw data,
            # independently checks the legacy repair, and compares reference.
            class FakeSolver:
                def candidates(self, short, seed, c16, c32):
                    assert short == damaged[4:-6]
                    assert c16 == binascii.crc_hqx(data[1], seed)
                    assert c32 == binascii.crc32(data[1])
                    return 1, data[1]
            result = replay(path, FakeSolver())
            self.assertEqual(result["native_attempted"], 1)
            self.assertEqual(result["newly_recovered_unique_blocks"], 1)
            self.assertEqual(result["wire_saving_ms"], 2.61)
            self.assertEqual(result.get("unique_wrong_reference", 0), 0)

    def test_timeout_tail_is_saved_but_not_used_as_authenticated_span(self):
        data = payload(0)
        frames = repair.InlineFrames(1, 512, magic=b"GB")
        raw = short_inline_frame(0, 0, data)[:-2]
        frames.append(raw)
        capture = RepairCapture(512, 1024)
        capture.round(0, 1, frames, 1, False)
        capture.finish_window(0, {0: data})
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "tail.repaircapture.json"
            capture.write(path, lambda _: None)
            record = json.loads(path.read_text())["records"][0]
            self.assertTrue(record["left_assumed"])
            self.assertEqual(record["right_boundary"], "unconfirmed")
            self.assertEqual(base64.b64decode(record["raw"]), raw)
            result = replay(path, None)
            self.assertEqual(result["unconfirmed_boundary"], 1)
            self.assertEqual(result["newly_recovered_unique_blocks"], 0)

    def test_missing_raw_and_size_limit_are_counted(self):
        data = payload(0)
        frames = repair.InlineFrames(1, 512, magic=b"GB")
        frames.append(short_inline_frame(0, 0, data))
        frames.anchors[1] = len(frames.raw)
        capture = RepairCapture(512, 1024)
        with patch("gba_repair_capture.MAX_BYTES", 1):
            capture.round(0, 1, frames, 1, True)
        frames.raw = None
        capture.round(0, 1, frames, 1, False)
        self.assertEqual(capture.retry_requests, 2)
        self.assertEqual(capture.uncaptured, 2)
        self.assertFalse(capture.records)


if __name__ == "__main__":
    unittest.main()
