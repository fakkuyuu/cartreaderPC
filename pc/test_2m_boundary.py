"""Regression tests for CRC16-valid 2M frames with a broken byte boundary.

Synthetic 512-byte data reproduces the exact failure class observed at
GBA ROM block 0x016C4C00: a dropped payload byte makes the low CRC byte
become payload and makes the high CRC byte plus the next frame's 'G'
look like a valid CRC16. No copyrighted ROM data is included.
"""
import binascii
import base64
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zlib
from unittest.mock import patch

from gba_retry import (HEADER, MAGIC, GBA_WIDE_WINDOW_MODE, GBA_64BLOCK_WINDOW_MODE,
                       GBA_128BLOCK_WINDOW_MODE, GBA_256BLOCK_WINDOW_MODE,
                       GBA_512BLOCK_WINDOW_MODE, GBA_256B_WIDE_WINDOW_MODE,
                       GBA_256B_512BLOCK_WINDOW_MODE, GBA_128B_WIDE_WINDOW_MODE,
                       GBA_128B_1024BLOCK_WINDOW_MODE, GBA_256B_1024BLOCK_WINDOW_MODE, receive_dump, receive_window,
                       retry_reply, retry_window_bytes, RX_PROFILE_KEYS, GBA_COMPACT_MODE)
from protocol import ProtocolError


BLOCK = 0x016C4C00 // 512
DROP_OFFSET = 379


def frame(index, round_number, payload=None):
    body = HEADER.pack(index, round_number, int(payload is None))
    if payload is not None:
        body += payload
    return MAGIC + body + struct.pack("<H", binascii.crc_hqx(body, 0xffff))


def collision_payload(index=BLOCK):
    payload = bytearray((37 * i + 13) & 255 for i in range(512))
    # Both indexes give CRC16 0x6176, and the 1-byte-loss CRC 0x4761.
    payload[:2] = {BLOCK: b"\x45\x51", 0: b"\x1e\x03"}[index]
    return bytes(payload)


def damaged_frame(index=BLOCK):
    original = frame(index, 0, collision_payload(index))
    assert original[-2:] == b"\x76\x61"
    # One payload byte is missing, including when the CRC16 happens to match.
    return original[:10 + DROP_OFFSET] + original[11 + DROP_OFFSET:]


def compact_frame(index, round_number, payload=None):
    end = int(payload is None)
    packed = (index & 1023) | (round_number << 10) | (end << 14)
    body = HEADER.pack(index, round_number, end) + (payload or b"")
    return MAGIC + struct.pack("<H", packed) + (payload or b"") + struct.pack("<H", binascii.crc_hqx(body, 0xffff))


class Event:
    def is_set(self):
        return False


class Clock:
    def __init__(self):
        self.value = 0

    def monotonic(self):
        self.value += 0.001
        return self.value


class Wire:
    def __init__(self, initial=b"", rounds=()):
        self.buffer = bytearray(initial)
        self.rounds = list(rounds)
        self.baudrate = 250000
        self.timeout = 0.125
        self.writes = []

    @property
    def in_waiting(self):
        return len(self.buffer)

    def read(self, size):
        result = bytes(self.buffer[:size])
        del self.buffer[:size]
        return result

    def write(self, payload):
        self.writes.append(bytes(payload))
        if payload[:1] == b"\xa7" and payload[1] == 0xff:
            if self.rounds:
                self.buffer.extend(self.rounds.pop(0))
        elif payload[:1] == b"\xa7" and self.rounds:
            self.buffer.extend(self.rounds.pop(0))
        return len(payload)

    def flush(self):
        pass


class Store:
    def __init__(self):
        self.contents = {}

    def dispatch(self, op, payload):
        assert op == 22
        index = int.from_bytes(payload[1:5], "little")
        self.contents[index] = payload[5:]
        return struct.pack("<BH", 0, len(payload) - 5)


class BoundaryTests(unittest.TestCase):
    def read_round(self, raw, first=BLOCK, count=1, block_size=512, rx_profile=None):
        wire = Wire(raw)
        blocks = {}
        with patch("gba_retry.time.monotonic", Clock().monotonic):
            _, ended = receive_window(
                wire, first, count, 0, blocks, Event(), None, block_size,
                rx_profile=rx_profile)
        return blocks, ended

    def test_exact_dropped_byte_collision_must_not_be_accepted(self):
        bad = damaged_frame()
        # The packet CRC still passes if the next marker's first byte is
        # treated as the high checksum byte: 0x61 0x47 -> 0x4761.
        forged = bad + frame(BLOCK, 0)
        checksum = binascii.crc_hqx(forged[4:4 + HEADER.size + 512], 0xffff)
        observed = int.from_bytes(forged[4 + HEADER.size + 512:
                                         4 + HEADER.size + 514], "little")
        self.assertEqual(checksum, 0x4761)
        self.assertEqual(checksum, observed)
        blocks, ended = self.read_round(forged)
        self.assertNotIn(BLOCK, blocks)
        # The complete end marker is still on the wire; resync may find it.
        self.assertTrue(ended)

    def test_corrupted_middle_frame_does_not_poison_other_blocks(self):
        final_payload = bytes([0x5a]) * 512
        raw = (damaged_frame() +
               frame(BLOCK + 1, 0, bytes([0x21]) * 512) +
               frame(BLOCK + 2, 0, final_payload) +
               frame(BLOCK, 0))
        blocks, ended = self.read_round(raw, count=3)
        self.assertTrue(ended)
        # Reject only the corrupt block; valid later frames can be rescued.
        self.assertEqual(blocks, {
            BLOCK + 1: bytes([0x21]) * 512,
            BLOCK + 2: final_payload,
        })

    def test_valid_magic_inside_payload_never_triggers_false_boundary(self):
        for size in (256, 512, 1024):
            with self.subTest(size=size):
                payload = bytearray((i * 17) & 255 for i in range(size))
                payload[3:7] = MAGIC
                payload[size // 2:size // 2 + 4] = MAGIC
                payload[-4:] = MAGIC
                blocks, ended = self.read_round(
                    frame(BLOCK, 0, bytes(payload)) + frame(BLOCK, 0),
                    block_size=size)
                self.assertTrue(ended)
                self.assertEqual(blocks[BLOCK], bytes(payload))

    def test_last_data_frame_requires_valid_end_marker(self):
        good = frame(BLOCK, 0, collision_payload())
        bad_end = bytearray(frame(BLOCK, 0))
        bad_end[-1] ^= 1
        blocks, ended = self.read_round(good + bad_end)
        self.assertFalse(ended)
        self.assertNotIn(BLOCK, blocks)

    def test_missing_end_marker_does_not_commit_last_frame(self):
        blocks, ended = self.read_round(frame(BLOCK, 0, collision_payload()))
        self.assertFalse(ended)
        self.assertNotIn(BLOCK, blocks)

    def run_transfer(self, rounds, store=None, *, length=512, window=1, block_size=512, rx_trace_path=None, compact=False):
        wire = Wire(frame(0xffffffff, 0xff), rounds=rounds)
        if store is None:
            store = Store()
        log = []
        with patch("gba_retry.time.monotonic", Clock().monotonic), patch(
                "gba_retry.time.sleep", lambda _: None):
            result = receive_dump(
                wire, store, 1, length, log.append, Event(), None,
                block_size=block_size, window=window, label="GBA", rx_trace_path=rx_trace_path, compact=compact)
        return wire, store, result, "".join(log)

    def test_rx_trace_keeps_missing_mask_chunk_boundaries_and_deficit_spans(self):
        payloads = [bytes([i + 1]) * 256 for i in range(4)]
        damaged = frame(1, 0, payloads[1])
        initial = (frame(0, 0, payloads[0]) + damaged[:35] + damaged[36:] +
                   frame(2, 0, payloads[2]) + frame(3, 0, payloads[3]) + frame(0, 0))
        retry = frame(1, 1, payloads[1]) + frame(0, 1)
        original_read = Wire.read
        def fragmented_read(wire, size):
            return original_read(wire, min(size, 17))
        with tempfile.TemporaryDirectory() as folder, patch.object(Wire, "read", fragmented_read):
            path = Path(folder) / "trace.json"
            wire, store, result, log = self.run_transfer(
                [initial, retry], length=1024, window=4, block_size=256, rx_trace_path=path)
            self.assertEqual(result[1], 1)
            self.assertEqual(store.contents, {i * 256: p for i, p in enumerate(payloads)})
            trace = json.loads(path.read_text(encoding="utf-8"))
            first, second = trace["rounds"]
            self.assertEqual(first["missing_mask"], "0x2")
            self.assertEqual(second["requested_mask"], "0x2")
            self.assertEqual(second["missing_mask"], "0x0")
            self.assertEqual(trace["summary"]["initial_missing_blocks"], 1)
            self.assertEqual(trace["summary"]["anchor_deficit_bytes"], 1)
            self.assertEqual(first["anchor_spans"][0]["deficit_bytes"], 1)
            self.assertEqual(first["anchor_spans"][0]["next_block"], 2)
            self.assertTrue(any(e["kind"] == "data_crc" and e["index"] == 1 for e in first["rejects"]))
            packed = zlib.decompress(base64.b64decode(first["chunk_ends_u32le_zlib_b64"]))
            ends = [v[0] for v in struct.iter_unpack("<I", packed)]
            self.assertEqual(ends[-1], len(initial))
            self.assertEqual(ends[0], 17)
            self.assertIn("[GBA 2M RX trace]", log)

    def test_rx_trace_write_failure_does_not_fail_validated_dump(self):
        payload = bytes(512)
        with tempfile.TemporaryDirectory() as folder:
            wire, store, result, log = self.run_transfer(
                [frame(0, 0, payload) + frame(0, 0)], rx_trace_path=Path(folder) / "missing" / "trace.json")
        self.assertEqual(result[1], 0)
        self.assertEqual(store.contents, {0: payload})
        self.assertIn("Could not save diagnostic", log)

    def test_selective_retry_repairs_crc16_valid_dropped_byte(self):
        bad_round = damaged_frame(0) + frame(0, 0)
        good_round = frame(0, 1, collision_payload(0)) + frame(0, 1)
        # Real CRC16 collision in round zero must trigger a selective
        # retransmit rather than persist the shifted bytes to the ROM.
        wire, store, result, log = self.run_transfer([bad_round, good_round])
        self.assertEqual(result[1], 1)
        self.assertEqual(store.contents, {0: collision_payload(0)})
        self.assertIn("retransmitted 1 blocks", log)

    def test_host_profile_counts_missing_end_marker(self):
        payload = collision_payload(0)
        bad_round = frame(0, 0, payload)
        good_round = frame(0, 1, payload) + frame(0, 1)
        wire, store, result, log = self.run_transfer([bad_round, good_round])
        self.assertEqual(result[1], 1)
        self.assertEqual(store.contents, {0: payload})
        self.assertIn("ready_timeouts=0 reply_rounds=2 end_timeouts=1", log)
        self.assertIn("timeout_missing_blocks=1 idle_timeout_nominal_ms=100", log)
        self.assertIn("short_idle_timeouts=1 data_idle_ms=100", log)

    def test_silent_gba_round_keeps_long_idle_timeout(self):
        payload = collision_payload(0)
        good_round = frame(0, 1, payload) + frame(0, 1)
        wire, store, result, log = self.run_transfer([b"", good_round])
        self.assertEqual(result[1], 1)
        self.assertEqual(store.contents, {0: payload})
        self.assertIn("timeout_missing_blocks=1 idle_timeout_nominal_ms=450", log)
        self.assertIn("short_idle_timeouts=0 data_idle_ms=100", log)

    def test_data_idle_override_shortens_only_post_receive_deadline(self):
        for raw, idle_ms, expected in (
                (b"", 100, 0.45),
                (frame(BLOCK, 0, collision_payload()), 100, 0.10),
                (frame(BLOCK, 0, collision_payload()), 450, 0.45)):
            with self.subTest(received=len(raw), idle_ms=idle_ms):
                clock = Clock()
                blocks = {}
                with patch("gba_retry.time.monotonic", clock.monotonic):
                    received, ended = receive_window(
                        Wire(raw), BLOCK, 1, 0, blocks, Event(), None, 512,
                        data_idle_ms=idle_ms)
                self.assertFalse(ended)
                self.assertEqual(received, len(raw))
                self.assertEqual(blocks, {})
                self.assertAlmostEqual(clock.value, expected, delta=0.01)

    def test_host_profile_distinguishes_retry_from_end_timeout(self):
        bad_round = damaged_frame(0) + frame(0, 0)
        good_round = frame(0, 1, collision_payload(0)) + frame(0, 1)
        wire, store, result, log = self.run_transfer([bad_round, good_round])
        self.assertEqual(result[1], 1)
        self.assertIn("ready_timeouts=0 reply_rounds=2 end_timeouts=0", log)
        self.assertIn("timeout_missing_blocks=0 idle_timeout_nominal_ms=0", log)

    def test_host_profile_clean_transfer_has_no_timeout(self):
        payload = collision_payload(0)
        wire, store, result, log = self.run_transfer(
            [frame(0, 0, payload) + frame(0, 0)])
        self.assertEqual(result[1], 0)
        self.assertEqual(store.contents, {0: payload})
        self.assertIn("ready_timeouts=0 reply_rounds=1 end_timeouts=0", log)
        self.assertIn("timeout_missing_blocks=0 idle_timeout_nominal_ms=0", log)

    def test_wide_window_requires_explicit_compatible_mode(self):
        for mode in (0, 9, 11, 12, 13, 14, 15):
            self.assertEqual(retry_window_bytes(mode, 512), 8192)
        self.assertEqual(retry_window_bytes(GBA_WIDE_WINDOW_MODE, 512), 16384)
        for size in (256, 1024):
            self.assertEqual(retry_window_bytes(GBA_WIDE_WINDOW_MODE, size), 0)
        for mode, requested in ((GBA_WIDE_WINDOW_MODE, 16384),
                                (GBA_64BLOCK_WINDOW_MODE, 32768),
                                (GBA_128BLOCK_WINDOW_MODE, 65536),
                                (GBA_256BLOCK_WINDOW_MODE, 131072),
                                (GBA_512BLOCK_WINDOW_MODE, 262144)):
            self.assertEqual(retry_window_bytes(mode, 512, 262144), requested)
            self.assertEqual(retry_window_bytes(mode, 512), requested if requested <= 65536 else 0)
            for configured in (8192, 16384, 32768, 65536, 131072, 262144, 524288):
                expected = requested if configured >= requested else 0
                self.assertEqual(retry_window_bytes(mode, 512, configured), expected)
            for configured in (str(requested), 0, None, 1048576):
                self.assertEqual(retry_window_bytes(mode, 512, configured), 0)
            for size in (256, 1024):
                self.assertEqual(retry_window_bytes(mode, size), 0)

    def test_256b_wide_modes_negotiate_compatible_frames_only(self):
        for mode in range(GBA_256B_WIDE_WINDOW_MODE,
                          GBA_256B_512BLOCK_WINDOW_MODE + 1):
            requested = 16384 << (mode - GBA_256B_WIDE_WINDOW_MODE)
            for cap in (8192, 16384, 32768, 65536, 131072, 262144, 524288):
                self.assertEqual(retry_window_bytes(mode, 256, cap),
                                 requested if cap >= requested else 0)
                for size in (512, 1024):
                    self.assertEqual(retry_window_bytes(mode, size, cap), 0)
            for invalid in (None, True, str(requested), 0, 1048576):
                self.assertEqual(retry_window_bytes(mode, 256, invalid), 0)
        self.assertEqual(retry_window_bytes(0, 256, 131072), 8192)
        self.assertEqual(retry_window_bytes(GBA_256B_512BLOCK_WINDOW_MODE, 256, 262144),
                         131072)

    def test_128b_wide_modes_negotiate_compatible_frames_only(self):
        for mode in range(GBA_128B_WIDE_WINDOW_MODE,
                          GBA_128B_1024BLOCK_WINDOW_MODE + 1):
            requested = 8192 << (mode - GBA_128B_WIDE_WINDOW_MODE)
            for cap in (8192, 16384, 32768, 65536, 131072, 262144, 524288):
                self.assertEqual(retry_window_bytes(mode, 128, cap),
                                 requested if cap >= requested else 0)
                for size in (256, 512, 1024):
                    self.assertEqual(retry_window_bytes(mode, size, cap), 0)
            for invalid in (None, True, str(requested), 0, 1048576):
                self.assertEqual(retry_window_bytes(mode, 128, invalid), 0)
        for mode in (0, 9, 11, 12, 13, 14, 15, *range(16, 25)):
            self.assertEqual(retry_window_bytes(mode, 128, 131072), 0)
        self.assertEqual(retry_window_bytes(GBA_128B_1024BLOCK_WINDOW_MODE, 128, 262144),
                         131072)

    def test_128b_full_window_retry_high_bits_and_partial_tail(self):
        window = 1024
        total = window + 19
        payloads = [struct.pack("<H", i) * 64 for i in range(total)]
        missing = {0, 7, 8, 127, 128, 255, 256, 511, 512, 1023}
        def damaged(index):
            raw = frame(index, 0, payloads[index])
            return raw[:30] + raw[31:]
        initial = b"".join(damaged(i) if i in missing else frame(i, 0, payloads[i])
                           for i in range(window)) + frame(0, 0)
        retry = b"".join(frame(i, 1, payloads[i])
                         for i in sorted(missing)) + frame(0, 1)
        tail = b"".join(frame(i, 0, payloads[i])
                        for i in range(window, total - 1)) + frame(window, 0)
        tail_retry = frame(total - 1, 1, payloads[-1]) + frame(window, 1)
        wire, store, result, log = self.run_transfer(
            [initial, retry, tail, tail_retry], length=total * 128,
            window=window, block_size=128)
        self.assertEqual(result[1], len(missing) + 1)
        self.assertEqual(store.contents, {i * 128: p for i, p in enumerate(payloads)})
        self.assertEqual(wire.writes, [
            retry_reply(0xff, 0, 128), retry_reply(0, sum(1 << i for i in missing), 128),
            retry_reply(1, 0, 128), retry_reply(0, 1 << 18, 128), retry_reply(1, 0, 128)])
        self.assertEqual([len(reply) for reply in wire.writes], [132] * 5)
        self.assertIn("reply_rounds=4 end_timeouts=0", log)
        self.assertIn("ended_deficit_bytes=150", log)

    def test_128b_all_1024_blocks_retried(self):
        payloads = [struct.pack("<H", i) * 64 for i in range(1024)]
        retry = b"".join(frame(i, 1, p) for i, p in enumerate(payloads)) + frame(0, 1)
        wire, store, result, log = self.run_transfer(
            [frame(0, 0), retry], length=131072, window=1024, block_size=128)
        self.assertEqual(result[1], 1024)
        self.assertEqual(store.contents, {i * 128: p for i, p in enumerate(payloads)})
        self.assertEqual(wire.writes[1], retry_reply(0, (1 << 1024) - 1, 128))

    def test_compact_negotiation_and_legacy_ready(self):
        self.assertEqual(retry_window_bytes(GBA_COMPACT_MODE, 256, 262144), 262144)
        self.assertEqual(retry_window_bytes(GBA_COMPACT_MODE, 256, 131072), 0)
        for size in (128, 512, 1024):
            self.assertEqual(retry_window_bytes(GBA_COMPACT_MODE, size, 262144), 0)
        payloads = [struct.pack("<I", i) * 64 for i in range(1026)]
        missing = {7, 511, 1023}
        def raw(i):
            data = compact_frame(i, 0, payloads[i])
            return data[:35] + data[36:] if i in missing else data
        initial = b"".join(raw(i) for i in range(1024)) + compact_frame(0, 0)
        retry = b"".join(compact_frame(i, 1, payloads[i]) for i in sorted(missing)) + compact_frame(0, 1)
        tail = compact_frame(1024, 0, payloads[1024]) + compact_frame(1025, 0, payloads[1025]) + compact_frame(1024, 0)
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "compact.json"
            wire, store, result, log = self.run_transfer([initial, retry, tail],
                length=1026 * 256, block_size=256, window=1024, compact=True, rx_trace_path=path)
            report = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(store.contents, {i * 256: p for i, p in enumerate(payloads)})
        self.assertEqual(result[1], len(missing))
        self.assertEqual(wire.writes, [retry_reply(0xff, 0, 128),
            retry_reply(0, sum(1 << i for i in missing), 128), retry_reply(1, 0, 128), retry_reply(0, 0, 128)])
        self.assertEqual(report["frame_overhead"], 8)
        self.assertIn("ended_deficit_bytes=3", log)

    def test_compact_wrong_window_and_reserved_bit_rejected(self):
        payload = bytes(256)
        bad = bytearray(compact_frame(1024, 0, payload))
        bad[5] |= 0x80
        raw = compact_frame(0, 0, payload) + bad + compact_frame(1024, 0)
        blocks = {}
        with patch("gba_retry.time.monotonic", Clock().monotonic):
            _, ended = receive_window(Wire(raw), 1024, 1, 0, blocks, Event(), None, 256,
                                      compact=True, requested_mask=1)
        self.assertTrue(ended)
        self.assertEqual(blocks, {})

    def test_compact_dropped_byte_crc_collision_rejected(self):
        # Construct a real CRC16 collision with the shifted trailer, then
        # require that exact next-marker boundary verification still rejects it.
        payload = bytearray(256)
        canonical = HEADER.pack(0, 0, 0)
        for value in range(65536):
            payload[-2:] = struct.pack("<H", value)
            check = binascii.crc_hqx(canonical + payload, 0xffff)
            shifted = payload[:20] + payload[21:] + bytes((check & 255,))
            if binascii.crc_hqx(canonical + shifted, 0xffff) == ((check >> 8) | (MAGIC[0] << 8)):
                break
        else:
            self.fail("No collision generated")
        raw = compact_frame(0, 0, payload)
        raw = raw[:26] + raw[27:] + compact_frame(0, 0)
        blocks = {}
        with patch("gba_retry.time.monotonic", Clock().monotonic):
            _, ended = receive_window(Wire(raw), 0, 1, 0, blocks, Event(), None, 256,
                                      compact=True, requested_mask=1)
        self.assertTrue(ended)
        self.assertEqual(blocks, {})

    def test_256b_1024block_window_negotiation(self):
        mode = GBA_256B_1024BLOCK_WINDOW_MODE
        self.assertEqual(retry_window_bytes(mode, 256, 262144), 262144)
        self.assertEqual(retry_window_bytes(mode, 256, 131072), 0)
        for block_size in (128, 512, 1024):
            self.assertEqual(retry_window_bytes(mode, block_size, 262144), 0)

    def test_256b_1024block_window_retries_last_block(self):
        block_size = 256
        window = 1024
        block = bytes(range(block_size))
        initial = b"".join(frame(i, 0, block) for i in range(window - 1)) + frame(0, 0)
        retry = frame(window - 1, 1, block) + frame(0, 1)
        wire, store, result, _ = self.run_transfer(
            [initial, retry], length=block_size * window, window=window, block_size=block_size)
        self.assertEqual(result[1], 1)
        self.assertEqual(store.contents, {i * block_size: block for i in range(window)})
        self.assertEqual(wire.writes, [
            retry_reply(0xff, 0, 128), retry_reply(0, 1 << 1023, 128), retry_reply(1, 0, 128)])

    def test_1024block_window_is_gba_only(self):
        for size, label, window in ((512, "GBA", 1024), (128, "N64", 1024),
                                    (128, "GBA", 1025)):
            with self.assertRaisesRegex(ValueError, "2M window"):
                receive_dump(Wire(), Store(), 1, size * window, lambda _: None,
                             Event(), None, block_size=size, window=window, label=label)

    def test_256b_full_window_retry_high_bits_and_partial_tail(self):
        window = 512
        total = window + 19
        payloads = [struct.pack("<H", i) * 128 for i in range(total)]
        missing = {0, 7, 8, 127, 128, 255, 256, 511}
        # Omit a single payload byte from the specified frame, so it is
        # rejected while intact later frames can still be recovered.
        def damaged(index):
            raw = frame(index, 0, payloads[index])
            return raw[:30] + raw[31:]
        initial = b"".join(damaged(i) if i in missing else frame(i, 0, payloads[i])
                           for i in range(window)) + frame(0, 0)
        retry = b"".join(frame(i, 1, payloads[i])
                         for i in sorted(missing)) + frame(0, 1)
        tail = b"".join(frame(i, 0, payloads[i])
                        for i in range(window, total - 1)) + frame(window, 0)
        tail_retry = frame(total - 1, 1, payloads[-1]) + frame(window, 1)
        wire, store, result, log = self.run_transfer(
            [initial, retry, tail, tail_retry], length=total * 256,
            window=window, block_size=256)
        self.assertEqual(result[1], len(missing) + 1)
        self.assertEqual(store.contents, {i * 256: p for i, p in enumerate(payloads)})
        self.assertEqual(wire.writes, [
            retry_reply(0xff, 0, 64), retry_reply(0, sum(1 << i for i in missing), 64),
            retry_reply(1, 0, 64), retry_reply(0, 1 << 18, 64), retry_reply(1, 0, 64)])
        self.assertIn("reply_rounds=4 end_timeouts=0", log)
        self.assertIn("ended_deficit_bytes=276", log)

    def test_256b_all_512_blocks_retried(self):
        payloads = [struct.pack("<H", i) * 128 for i in range(512)]
        retry = b"".join(frame(i, 1, p) for i, p in enumerate(payloads)) + frame(0, 1)
        wire, store, result, log = self.run_transfer(
            [frame(0, 0), retry], length=131072, window=512, block_size=256)
        self.assertEqual(result[1], 512)
        self.assertEqual(store.contents, {i * 256: p for i, p in enumerate(payloads)})
        self.assertEqual(wire.writes[1], retry_reply(0, (1 << 512) - 1, 64))

    def test_wide_window_retransmits_high_mask_bits_and_partial_last_window(self):
        payloads = [bytes([i]) * 512 for i in range(35)]
        missing = {17, 31}
        initial = b"".join(frame(i, 0, payloads[i])
                           for i in range(32) if i not in missing) + frame(0, 0)
        retry = b"".join(frame(i, 1, payloads[i])
                         for i in sorted(missing)) + frame(0, 1)
        tail = b"".join(frame(i, 0, payloads[i])
                        for i in range(32, 35)) + frame(32, 0)
        wire, store, result, log = self.run_transfer(
            [initial, retry, tail], length=35 * 512, window=32)
        self.assertEqual(result[1], 2)
        self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
        self.assertEqual([len(reply) for reply in wire.writes], [8, 8, 8, 8])
        self.assertEqual([struct.unpack("<BBI", reply[:6]) for reply in wire.writes],
                         [(0xa7, 0xff, 0), (0xa7, 0, (1 << 17) | (1 << 31)),
                          (0xa7, 1, 0), (0xa7, 0, 0)])
        for reply in wire.writes:
            self.assertEqual(int.from_bytes(reply[6:], "little"),
                             binascii.crc_hqx(reply[:6], 0xffff))
        self.assertIn("reply_rounds=3 end_timeouts=0", log)

    def test_64block_window_high_mask_bits_and_partial_tail(self):
        payloads = [bytes([i]) * 512 for i in range(99)]
        missing = {31, 32, 63}
        initial = b"".join(frame(i, 0, payloads[i])
                           for i in range(64) if i not in missing) + frame(0, 0)
        retry = b"".join(frame(i, 1, payloads[i])
                         for i in sorted(missing)) + frame(0, 1)
        tail = b"".join(frame(i, 0, payloads[i])
                        for i in range(64, 98)) + frame(64, 0)
        tail_retry = frame(98, 1, payloads[98]) + frame(64, 1)
        wire, store, result, log = self.run_transfer(
            [initial, retry, tail, tail_retry], length=99 * 512, window=64)
        self.assertEqual(result[1], 4)
        self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
        self.assertEqual([len(reply) for reply in wire.writes], [12] * 5)
        self.assertEqual([struct.unpack("<BBQ", reply[:10]) for reply in wire.writes],
                         [(0xa7, 0xff, 0), (0xa7, 0, (1 << 31) | (1 << 32) | (1 << 63)),
                          (0xa7, 1, 0), (0xa7, 0, 1 << 34), (0xa7, 1, 0)])
        for reply in wire.writes:
            self.assertEqual(int.from_bytes(reply[10:], "little"),
                             binascii.crc_hqx(reply[:10], 0xffff))
        self.assertIn("reply_rounds=4 end_timeouts=0", log)

    def test_64block_window_requests_all_missing_bits_after_empty_round(self):
        payloads = [bytes([i]) * 512 for i in range(64)]
        retry = b"".join(frame(i, 1, data) for i, data in enumerate(payloads)) + frame(0, 1)
        wire, store, result, log = self.run_transfer(
            [frame(0, 0), retry], length=64 * 512, window=64)
        self.assertEqual(result[1], 64)
        self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
        self.assertEqual(struct.unpack("<BBQ", wire.writes[1][:10]), (0xa7, 0, (1 << 64) - 1))
        self.assertIn("reply_rounds=2 end_timeouts=0", log)

    def test_reply_packet_compatibility(self):
        for size, fmt in ((2, "<BBH"), (4, "<BBI"), (8, "<BBQ")):
            for mask in (0, 1, 1 << (size * 8 - 1), (1 << (size * 8)) - 1):
                body = struct.pack(fmt, 0xa7, 3, mask)
                expected = body + struct.pack("<H", binascii.crc_hqx(body, 0xffff))
                self.assertEqual(retry_reply(3, mask, size), expected)

    def test_128block_window_high_bits_and_partial_tail(self):
        payloads = [bytes([i]) * 512 for i in range(193)]
        missing = {7, 8, 63, 64, 127}
        initial = b"".join(frame(i, 0, payloads[i])
                           for i in range(128) if i not in missing) + frame(0, 0)
        retry = b"".join(frame(i, 1, payloads[i])
                         for i in sorted(missing)) + frame(0, 1)
        tail = b"".join(frame(i, 0, payloads[i])
                        for i in range(128, 192)) + frame(128, 0)
        tail_retry = frame(192, 1, payloads[192]) + frame(128, 1)
        wire, store, result, log = self.run_transfer(
            [initial, retry, tail, tail_retry], length=193 * 512, window=128)
        self.assertEqual(result[1], 6)
        self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
        self.assertEqual([len(reply) for reply in wire.writes], [20] * 5)
        expected = [(0xff, 0), (0, sum(1 << i for i in missing)),
                    (1, 0), (0, 1 << 64), (1, 0)]
        for reply, (round_number, mask) in zip(wire.writes, expected):
            self.assertEqual(reply[:2], bytes((0xa7, round_number)))
            self.assertEqual(int.from_bytes(reply[2:18], "little"), mask)
            self.assertEqual(int.from_bytes(reply[18:], "little"),
                             binascii.crc_hqx(reply[:18], 0xffff))
        self.assertIn("reply_rounds=4 end_timeouts=0", log)

    def test_128block_window_all_missing_bits(self):
        payloads = [bytes([i]) * 512 for i in range(128)]
        retry = b"".join(frame(i, 1, data) for i, data in enumerate(payloads)) + frame(0, 1)
        wire, store, result, log = self.run_transfer(
            [frame(0, 0), retry], length=128 * 512, window=128)
        self.assertEqual(result[1], 128)
        self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
        self.assertEqual(wire.writes[1][2:18], bytes([255]) * 16)
        self.assertIn("reply_rounds=2 end_timeouts=0", log)

    def test_large_windows_high_bits_partial_tail_and_exact_offsets(self):
        for window in (256, 512):
            with self.subTest(window=window):
                total = window + window // 2 + 1
                payloads = [struct.pack("<H", i) * 256 for i in range(total)]
                missing = {0, 7, 8, 127, 128, 255, window - 1}
                if window == 512:
                    missing.add(256)
                initial = b"".join(frame(i, 0, payloads[i])
                                   for i in range(window) if i not in missing) + frame(0, 0)
                retry = b"".join(frame(i, 1, payloads[i])
                                 for i in sorted(missing)) + frame(0, 1)
                tail = b"".join(frame(i, 0, payloads[i])
                                for i in range(window, total - 1)) + frame(window, 0)
                tail_retry = frame(total - 1, 1, payloads[-1]) + frame(window, 1)
                wire, store, result, log = self.run_transfer(
                    [initial, retry, tail, tail_retry], length=total * 512, window=window)
                self.assertEqual(result[1], len(missing) + 1)
                self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
                self.assertEqual([len(reply) for reply in wire.writes], [window // 8 + 4] * 5)
                expected = [(0xff, 0), (0, sum(1 << i for i in missing)),
                            (1, 0), (0, 1 << (window // 2)), (1, 0)]
                for reply, (round_number, mask) in zip(wire.writes, expected):
                    self.assertEqual(reply[:2], bytes((0xa7, round_number)))
                    self.assertEqual(int.from_bytes(reply[2:-2], "little"), mask)
                    self.assertEqual(int.from_bytes(reply[-2:], "little"),
                                     binascii.crc_hqx(reply[:-2], 0xffff))
                self.assertIn("reply_rounds=4 end_timeouts=0", log)

    def test_large_window_all_missing_bits(self):
        for window in (256, 512):
            with self.subTest(window=window):
                payloads = [struct.pack("<H", i) * 256 for i in range(window)]
                retry = b"".join(frame(i, 1, data) for i, data in enumerate(payloads)) + frame(0, 1)
                wire, store, result, log = self.run_transfer(
                    [frame(0, 0), retry], length=window * 512, window=window)
                self.assertEqual(result[1], window)
                self.assertEqual(store.contents, {i * 512: data for i, data in enumerate(payloads)})
                self.assertEqual(wire.writes[1][2:-2], bytes([255]) * (window // 8))
                self.assertIn("reply_rounds=2 end_timeouts=0", log)

    def test_rx_profile_distinguishes_crc_failure_and_boundary_collision(self):
        payload = collision_payload()
        bad_crc = bytearray(frame(BLOCK, 0, payload))
        bad_crc[-2] ^= 1
        for raw, key in ((bytes(bad_crc), "data_crc_reject"),
                         (damaged_frame(), "boundary_magic_reject")):
            with self.subTest(key=key):
                profile = dict.fromkeys(RX_PROFILE_KEYS, 0)
                blocks, ended = self.read_round(
                    raw + frame(BLOCK, 0), rx_profile=profile)
                self.assertEqual(blocks, {})
                self.assertTrue(ended)
                self.assertEqual(profile[key], 1)
                other = "boundary_magic_reject" if key == "data_crc_reject" else "data_crc_reject"
                self.assertEqual(profile[other], 0)

    def test_rx_profile_records_bad_end_and_uncommitted_tail(self):
        payload = collision_payload()
        bad_end = bytearray(frame(BLOCK, 0))
        bad_end[-1] ^= 1
        profile = dict.fromkeys(RX_PROFILE_KEYS, 0)
        blocks, ended = self.read_round(
            frame(BLOCK, 0, payload) + bad_end, rx_profile=profile)
        self.assertEqual(blocks, {})
        self.assertFalse(ended)
        self.assertEqual(profile["boundary_end_crc_reject"], 1)
        self.assertEqual(profile["end_crc_reject"], 1)
        profile = dict.fromkeys(RX_PROFILE_KEYS, 0)
        blocks, ended = self.read_round(
            frame(BLOCK, 0, payload), rx_profile=profile)
        self.assertEqual(blocks, {})
        self.assertFalse(ended)
        self.assertEqual(profile["timeout_tail_bytes"], 524)

    def test_rx_profile_round_byte_accounting(self):
        payload = collision_payload(0)
        clean_retry = frame(0, 1, payload) + frame(0, 1)
        for bad_round, end_deficit, timeout_deficit in (
                (damaged_frame(0) + frame(0, 0), 1, 0),
                (frame(0, 0, payload), 0, 12),
                (frame(0, 0), 524, 0)):
            with self.subTest(end_deficit=end_deficit, timeout_deficit=timeout_deficit):
                wire, store, result, log = self.run_transfer([bad_round, clean_retry])
                self.assertEqual(result[1], 1)
                self.assertEqual(store.contents, {0: payload})
                line = next(line for line in log.splitlines() if "[GBA 2M RX profile]" in line)
                profile = dict((key, int(value)) for key, value in
                               (field.split("=") for field in line.split("] ", 1)[1].split()))
                self.assertEqual(profile["expected_wire_bytes"], 1072)
                self.assertEqual(profile["received_wire_bytes"], 1072 - end_deficit - timeout_deficit)
                self.assertEqual(profile["ended_deficit_bytes"], end_deficit)
                self.assertEqual(profile["timeout_deficit_bytes"], timeout_deficit)
                self.assertEqual(profile["surplus_bytes"], 0)
                self.assertEqual(profile["round0_sent"], 1)
                self.assertEqual(profile["round0_missing"], 1)
                self.assertEqual(profile["retry_sent"], 1)
                self.assertEqual(profile["retry_missing"], 0)

    def test_retry_limit_fails_closed_without_saving_rom(self):
        rounds = [frame(0, n, bytes([0x42]) * 512) for n in range(10)]
        store = Store()
        with self.assertRaisesRegex(ProtocolError, "retry limit"):
            self.run_transfer(rounds, store=store)
        self.assertEqual(store.contents, {})


if __name__ == "__main__":
    unittest.main()
