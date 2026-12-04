import binascii
from hashlib import sha256
import struct
import unittest
from unittest.mock import patch

import gba_crc_repair as repair
from gba_retry import HEADER, receive_dump, retry_reply, retry_window_bytes
from test_2m_boundary import Clock, Event, Store, Wire, compact_frame, frame


def digest_reply(first, mask, digests):
    prefix = b"GCR1" + struct.pack("<I", first)
    body = prefix + b"".join(struct.pack("<I", digest) for digest in digests)
    return body + struct.pack("<H", binascii.crc_hqx(mask.to_bytes(128, "little") + body, 0xffff))


class RepairTests(unittest.TestCase):
    def test_mode_and_legacy_window(self):
        for mode in (31, 32):
            self.assertEqual(retry_window_bytes(mode, 256, 262144), 262144)
            self.assertEqual(retry_window_bytes(mode, 512, 262144), 0)
            self.assertEqual(retry_window_bytes(mode, 256, 131072), 0)

    def test_every_deletion_including_runs_of_identical_bytes(self):
        for data in (bytes(range(256)), bytes(256), bytes([255])*256):
            seed = binascii.crc_hqx(HEADER.pack(1126, 0, 0), 0xffff)
            checksum = binascii.crc_hqx(data, seed)
            for pos in range(256):
                recovered = repair.insertions(data[:pos]+data[pos+1:], seed, checksum)
                self.assertIn(data, recovered)

    def test_ambiguous_crc32_or_duplicate_identical_content(self):
        blocks = {}
        options = {1: {b"one", b"two"}, 2: {b"one"}}
        wire = Wire(digest_reply(0, 6, [123, 123]))
        with patch("gba_crc_repair.binascii.crc32", return_value=123):
            self.assertEqual(repair.confirm(wire, 0, options, retry_reply(128, 6, 128),
                                            blocks, Event(), None), (1, 0))
        self.assertEqual(blocks, {2: b"one"})

    def test_transfer_and_safe_fallback(self):
        # Generate reproducible nonperiodic data; no real ROM is a fixture.
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(8)) for i in range(5)]
        original = [compact_frame(i, 0, payload) for i, payload in enumerate(data)]
        requested = (1 << 1) | (1 << 3)
        for fault in ("none", "packet_crc", "digest", "timeout", "short", "wrong_window", "wrong_mask"):
            with self.subTest(fault=fault):
                damaged = original.copy()
                for i in (1, 3):
                    at = 6 + (0 if i == 1 else 255)
                    damaged[i] = damaged[i][:at] + damaged[i][at+1:]
                digests = [binascii.crc32(data[i]) for i in (1, 3)]
                if fault == "digest":
                    digests[1] ^= 1
                packet = digest_reply(1024 if fault=="wrong_window" else 0,
                                      6 if fault=="wrong_mask" else requested, digests)
                if fault == "packet_crc":
                    packet = packet[:-1] + bytes([packet[-1] ^ 1])
                elif fault == "short":
                    packet = packet[:9]
                elif fault == "timeout":
                    packet = b""
                rounds = [b"".join(damaged) + compact_frame(0, 0), packet]
                expected = [] if fault == "none" else [3] if fault == "digest" else [1, 3]
                if expected:
                    rounds.append(b"".join(compact_frame(i, 1, data[i]) for i in expected)
                                  + compact_frame(0, 1))
                wire, store, logs = Wire(frame(0xffffffff, 0xff), rounds), Store(), []
                with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, 5*256, logs.append, Event(), None,
                                              block_size=256, window=1024, compact=True, crc_repair=True)
                self.assertEqual(wire.writes[1], retry_reply(128, requested, 128))
                self.assertEqual(wire.writes[2], retry_reply(0, sum(1<<i for i in expected), 128))
                self.assertEqual(retries, len(expected))
                self.assertEqual(store.contents, {i*256: value for i, value in enumerate(data)})
                self.assertIn(f"recovered={2-len(expected)}", "".join(logs))

    def test_no_query_for_untrusted_or_missing_boundaries(self):
        capture = repair.ShortFrames(3)
        data = b"A" * 256
        raw = compact_frame(0, 0, data) + compact_frame(1, 0, data)[:-1] + compact_frame(2, 0, data)
        capture.append(raw)
        self.assertFalse(capture.candidates(0, {}))
        capture.anchors[:] = [0, -1, 527, -1]
        capture.raw[268] ^= 4  # wrong compact index
        self.assertFalse(capture.candidates(0, {}))
        capture.append(bytes(capture.limit))
        self.assertFalse(capture.candidates(0, {}))

    def test_high_window_index_and_first_and_last_byte(self):
        first = 1024
        data = bytes(range(256))
        for offset in (0, 255):
            a = compact_frame(first, 0, data)
            damaged = compact_frame(first+1, 0, data)
            c = compact_frame(first, 0)
            cap = repair.ShortFrames(2)
            cap.append(a + damaged[:6+offset] + damaged[7+offset:] + c)
            cap.anchors[:] = [0,-1,527]
            self.assertIn(data, cap.candidates(first, {})[first+1])
