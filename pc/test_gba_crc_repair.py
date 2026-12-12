import binascii
from hashlib import sha256
import struct
import unittest
from unittest.mock import patch

import gba_crc_repair as repair
from gba_retry import HEADER, receive_dump, retry_reply, retry_window_bytes
from protocol import ProtocolError
from test_2m_boundary import Clock, Event, Store, Wire, compact_frame, frame


def digest_reply(first, mask, digests):
    prefix = b"GCR1" + struct.pack("<I", first)
    body = prefix + b"".join(struct.pack("<I", digest) for digest in digests)
    return body + struct.pack("<H", binascii.crc_hqx(mask.to_bytes(128, "little") + body, 0xffff))


def inline_frame(index, round_number, payload=None):
    data = compact_frame(index, round_number, payload)
    return data if payload is None else data + struct.pack("<I", binascii.crc32(payload))


def short_inline_frame(index, round_number, payload=None):
    raw = inline_frame(index, round_number, payload)
    return raw[:2] + raw[4:]


class ControlWire(Wire):
    """UART stream: accumulate host writes until the full control packet arrives."""
    def __init__(self, *args, control_size=132):
        super().__init__(*args)
        self.control = bytearray()
        self.control_size = control_size

    def write(self, payload):
        self.control.extend(payload)
        if len(self.control) == self.control_size:
            super().write(bytes(self.control))
            self.control.clear()
        elif len(self.control) > self.control_size:
            raise AssertionError("control packet overrun")
        return len(payload)


class RepairTests(unittest.TestCase):
    def test_mode_and_legacy_window(self):
        for mode in (31, 32, 33, 34):
            self.assertEqual(retry_window_bytes(mode, 256, 262144), 262144)
            self.assertEqual(retry_window_bytes(mode, 512, 262144), 0)
            self.assertEqual(retry_window_bytes(mode, 256, 131072), 0)

    def test_single_pass_preserves_exact_candidate_set(self):
        import random

        # Independent copy of the prior two-pass solver, kept in tests.
        def reference(short, state, target):
            table, reverse = repair.TABLE, repair.REVERSE
            backward = [target]
            for byte in reversed(short):
                index = reverse[target & 255]
                target = ((index ^ byte) << 8) | ((target ^ table[index]) >> 8)
                backward.append(target)
            options = set()
            for pos, wanted in enumerate(reversed(backward)):
                shifted = (state << 8) & 65535
                index = reverse[wanted & 255]
                if shifted ^ table[index] == wanted:
                    value = index ^ (state >> 8)
                    options.add(short[:pos] + bytes([value]) + short[pos:])
                if pos < len(short):
                    state = shifted ^ table[(state >> 8) ^ short[pos]]
            return options

        rng = random.Random(1234)
        for size in (256, 512):
            for data in (bytes(size), bytes([255])*size,
                         bytes(range(256))*(size//256), bytes([0, 1])*(size//2),
                         rng.randbytes(size)):
                seed = rng.randrange(65536)
                target = binascii.crc_hqx(data, seed)
                for pos in range(size):
                    short = data[:pos] + data[pos+1:]
                    options = repair.insertions(short, seed, target)
                    self.assertEqual(options, reference(short, seed, target))
                    self.assertIn(data, options)
            for _ in range(128):
                data = rng.randbytes(size)
                seed, pos = rng.randrange(65536), rng.randrange(size)
                short = data[:pos] + data[pos+1:]
                for target in (binascii.crc_hqx(data, seed), rng.randrange(65536)):
                    self.assertEqual(repair.insertions(short, seed, target),
                                     reference(short, seed, target))
        for size in (0, 254, 256, 510, 512):
            self.assertEqual(repair.insertions(bytes(size), 0xffff, 0), set())

    def test_mode35_timeout_repairs_only_bounded_interior(self):
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(16))
                for i in range(8)]
        # Block 0 has no validated left anchor. Block 2 is bounded on both
        # sides. Block 7 is complete but lacks a valid following marker.
        frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
        for i in (0, 2):
            frames[i] = frames[i][:40] + frames[i][41:]
        for ending in (b"", inline_frame(0, 0)[:6],
                       inline_frame(0, 0)[:-1] + bytes([inline_frame(0, 0)[-1] ^ 1])):
            with self.subTest(ending=ending):
                retry = b"".join(inline_frame(i, 1, data[i]) for i in (0, 7))
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [b"".join(frames) + ending, retry + inline_frame(0, 1)],
                                   control_size=68)
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"), patch("gba_retry.time.monotonic", Clock().monotonic):
                    _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append,
                                              Event(), None, block_size=512, window=512,
                                              compact=True, crc_repair=True, inline_crc=True)
                self.assertEqual(retries, 2)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 64),
                                              retry_reply(0, (1 << 0) | (1 << 7), 64),
                                              retry_reply(1, 0, 64)])
                self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
                self.assertIn("end_timeouts=1", "".join(logs))
                self.assertIn("timeout_missing_blocks=2 ", "".join(logs))
                self.assertIn("timeout_recovered=1 ", "".join(logs))

    def test_mode35_timeout_does_not_invent_end_anchor(self):
        data = bytes(range(256))*2
        first = 512
        short = inline_frame(first + 1, 0, data)
        short = short[:40] + short[41:]
        good = inline_frame(first, 0, data)
        capture = repair.InlineFrames(2, 512)
        capture.append(good + short)
        capture.anchors[0] = 0
        # Even a stale/artificial end anchor must not be used on timeout.
        capture.anchors[2] = len(capture.raw)
        blocks = {first: data}
        self.assertEqual(capture.recover(first, blocks, ended=False), (0, 0))
        self.assertNotIn(first + 1, blocks)

    def test_mode35_timeout_without_validated_anchors_never_repairs(self):
        data = bytes(range(256))*2
        raw = inline_frame(0, 0, data)
        capture = repair.InlineFrames(1, 512)
        capture.append(raw[:40] + raw[41:])
        blocks = {}
        self.assertEqual(capture.recover(0, blocks, ended=False), (0, 0))
        self.assertEqual(blocks, {})

    def test_mode35_overlap_stages_only_then_uses_original_anchored_result(self):
        first = 512
        data = [b"".join(sha256(struct.pack("<IH", first+i, k)).digest()
                         for k in range(16)) for i in range(3)]
        frames = [inline_frame(first+i, 0, value) for i, value in enumerate(data)]
        frames[1] = frames[1][:123] + frames[1][124:]
        end = inline_frame(first, 0)
        capture = repair.InlineFrames(3, 512)
        capture.append(b"".join(frames) + end)
        capture.anchors[0] = 0
        capture.observe_anchor(first, 0)
        capture.anchors[2] = len(frames[0]) + len(frames[1])
        capture.observe_anchor(first, 2)
        capture.anchors[3] = sum(map(len, frames))
        blocks = {first: data[0], first+2: data[2]}
        self.assertEqual(capture.overlap_recovered, 0)
        self.assertNotIn(first+1, blocks)
        # The exact same bounded span must reuse its verified candidates.
        # This also exercises the timeout path, which allows interior spans.
        with patch.object(capture, "_variants", side_effect=AssertionError("duplicate repair")):
            self.assertEqual(capture.recover(first, blocks, ended=False), (1, 1))
        self.assertEqual(blocks, {first+i: value for i, value in enumerate(data)})
        self.assertEqual(capture.overlap_recovered, 1)

    def test_mode35_overlap_preserves_raw_missing_counts_and_retry_masks(self):
        data = [b"".join(sha256(struct.pack("<IH", i, k)).digest()
                         for k in range(16)) for i in range(6)]
        frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
        frames[2] = frames[2][:80] + frames[2][81:]
        wire = ControlWire(frame(0xffffffff, 0xff),
                           [b"".join(frames) + inline_frame(0, 0)], control_size=68)
        store, logs = Store(), []
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append, Event(), None,
                                      block_size=512, window=512, compact=True,
                                      crc_repair=True, inline_crc=True)
        self.assertEqual(retries, 0)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 64), retry_reply(0, 0, 64)])
        self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
        log = "".join(logs)
        self.assertIn("round0_missing=1 ", log)
        self.assertIn("overlap_recovered=1 ", log)
        self.assertIn("attempted=1 recovered=1 fallback=0 ", log)

    def test_mode35_overlap_never_reuses_stale_anchor_key(self):
        first = 512
        data = [bytes([i])*512 for i in range(3)]
        frames = [inline_frame(first+i, 0, value) for i, value in enumerate(data)]
        frames[1] = frames[1][:100] + frames[1][101:]
        capture = repair.InlineFrames(3, 512)
        capture.append(b"".join(frames))
        capture.anchors[0] = 0
        capture.observe_anchor(first, 0)
        capture.anchors[2] = len(frames[0]) + len(frames[1])
        capture.observe_anchor(first, 2)
        # Change the later anchor: a staged result must not cross a
        # different frame boundary. No end marker can authenticate a tail.
        capture.anchors[2] -= 2
        blocks = {first: data[0], first+2: data[2]}
        self.assertEqual(capture.recover(first, blocks, ended=False), (0, 0))
        self.assertNotIn(first+1, blocks)
        self.assertEqual(capture.overlap_recovered, 0)

    def test_mode35_overlap_multi_span_and_adjacent_double(self):
        data = [b"".join(sha256(struct.pack("<IH", i, k)).digest()
                         for k in range(16)) for i in range(7)]
        for losses, expected_multi, expected_double in (
                ({1: (70,), 2: (100,), 3: (120,), 4: (180,)}, 4, 0),
                ({1: (70, 71)}, 0, 1),
                # The first frame could consume the next header's 'G'.
                # Structural ambiguity must defer to checksum-assisted
                # partitioning, not trigger expensive receive-path work.
                ({1: (70, 71), 2: (100,)}, 0, 0)):
            with self.subTest(losses=losses):
                frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
                for i, offsets in losses.items():
                    frames[i] = bytes(b for j, b in enumerate(frames[i]) if j not in offsets)
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [b"".join(frames) + inline_frame(0, 0)], control_size=68)
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append,
                                              Event(), None, block_size=512, window=512,
                                              compact=True, crc_repair=True, inline_crc=True)
                self.assertEqual(retries, 0)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 64), retry_reply(0, 0, 64)])
                self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
                log = "".join(logs)
                self.assertIn(f"overlap_multi_recovered={expected_multi} ", log)
                self.assertIn(f"overlap_double_recovered={expected_double} ", log)

    def test_mode35_overlap_defers_expensive_spans(self):
        data = [b"".join(sha256(struct.pack("<IH", i, k)).digest()
                         for k in range(16)) for i in range(7)]
        for losses in ({i: (80,) for i in range(1, 6)},
                       {1: (80, 81), 2: (100, 101)}):
            with self.subTest(losses=losses):
                last = max(losses) + 1
                frames = [inline_frame(i, 0, data[i]) for i in range(last+1)]
                for i, offsets in losses.items():
                    frames[i] = bytes(b for j, b in enumerate(frames[i]) if j not in offsets)
                capture = repair.InlineFrames(last+1, 512)
                capture.append(b"".join(frames) + inline_frame(0, 0))
                capture.anchors[0] = 0
                capture.observe_anchor(0, 0)
                capture.anchors[last] = sum(map(len, frames[:-1]))
                capture.observe_anchor(0, last)
                capture.anchors[last+1] = sum(map(len, frames))
                self.assertEqual(capture._staged, {})
                blocks = {0: data[0], last: data[last]}
                self.assertEqual(capture.recover(0, blocks), (len(losses), len(losses)))
                self.assertEqual(blocks, {i: data[i] for i in range(last+1)})
                self.assertEqual(capture.overlap_recovered, 0)

    def test_mode39_negotiation(self):
        self.assertEqual(retry_window_bytes(39, 512, 524288), 524288)
        self.assertEqual(retry_window_bytes(39, 512, 262144), 0)
        self.assertEqual(retry_window_bytes(39, 256, 524288), 0)
        self.assertEqual(retry_window_bytes(39, 1024, 524288), 0)

    def test_mode39_short_header_repairs_and_dual_crc(self):
        payload = b"".join(sha256(bytes([i])).digest() for i in range(16))
        for index, round_number in ((0, 0), (1023, 0), (1024, 1), (65535, 9)):
            original = short_inline_frame(index, round_number, payload)
            self.assertEqual(len(original), 522)
            self.assertEqual(len(short_inline_frame(index, round_number)), 6)
            header = original[:4]
            seed = binascii.crc_hqx(HEADER.pack(index, round_number, 0), 0xffff)
            for at in range(516):
                self.assertEqual(repair.InlineFrames._variants(
                    original[:at] + original[at+1:], header, seed, 512), {payload})
            for i, j in ((0, 1), (0, 3), (1, 20), (3, 515), (4, 5), (514, 515)):
                self.assertEqual(repair.InlineFrames._variants(
                    original[:i] + original[i+1:j] + original[j+1:], header, seed, 512), {payload})
            for at in (516, 518, 521):
                bad = original[:at] + bytes([original[at] ^ 1]) + original[at+1:]
                self.assertEqual(repair.InlineFrames._variants(bad, header, seed, 512), set())

    def test_mode39_full_window_sparse_retry_tail_and_finish(self):
        data = [b"GB" + b"".join(sha256(struct.pack("<IH", i, k)).digest()
                                for k in range(16))[:510] for i in range(1027)]
        initial = []
        for i in range(1024):
            raw = short_inline_frame(i, 0, data[i])
            if i == 510:
                raw = raw[:123] + raw[124:]
            if i == 1023:
                raw = raw[:-1] + bytes([raw[-1] ^ 1])
            initial.append(raw)
        retry = short_inline_frame(1023, 1, data[1023]) + short_inline_frame(0, 1)
        tail = b"".join(short_inline_frame(i, 0, data[i]) for i in range(1024, 1027))
        finish = b"GB2F" + struct.pack("<H", binascii.crc_hqx(b"GB2F", 0xffff))
        wire = ControlWire(frame(0xffffffff, 0xff),
                           [b"".join(initial) + short_inline_frame(0, 0), retry,
                            tail + short_inline_frame(1024, 0), finish], control_size=132)
        store, logs = Store(), []
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append,
                                      Event(), None, block_size=512, window=1024,
                                      compact=True, crc_repair=True, inline_crc=True,
                                      fast_handoff=True, short_header=True)
        self.assertEqual(retries, 1)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 128), retry_reply(0, 1 << 1023, 128),
                                      retry_reply(1, 0, 128), retry_reply(0, 0, 128)])
        self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
        self.assertIn("confirmed=1", "".join(logs))

    def test_mode39_legacy_fault_marker_is_still_reported(self):
        from gba_retry import receive_window
        status = bytes([0xff, 0xff, 0, 4, 5, 0])
        fault = b"GB2M" + status + struct.pack("<H", binascii.crc_hqx(status, 0xffff))
        errors, blocks = [], {}
        with patch("gba_retry.time.monotonic", Clock().monotonic):
            _, ended = receive_window(Wire(fault), 0, 1, 0, blocks, Event(), None, 512,
                                      compact=True, inline_crc=True, short_header=True,
                                      requested_mask=1, reader_errors=errors)
        self.assertFalse(ended)
        self.assertFalse(blocks)
        self.assertEqual(len(errors), 1)

    def test_mode38_negotiation(self):
        self.assertEqual(retry_window_bytes(38, 512, 524288), 524288)
        self.assertEqual(retry_window_bytes(38, 512, 262144), 0)
        self.assertEqual(retry_window_bytes(38, 256, 524288), 0)
        self.assertEqual(retry_window_bytes(38, 1024, 524288), 0)

    def test_mode38_final_marker_and_guard_fallback(self):
        payload = bytes(range(256))*2
        marker = b"GB2F" + struct.pack("<H", binascii.crc_hqx(b"GB2F", 0xffff))
        self.assertEqual(marker, bytes.fromhex("47 42 32 46 49 83"))
        for ending, confirmed in ((marker, 1), (b"", 0),
                                  (marker[:-1], 0),
                                  (marker[:-1] + bytes([marker[-1] ^ 1]), 0)):
            with self.subTest(ending=ending):
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [inline_frame(0, 0, payload) + inline_frame(0, 0), ending],
                                   control_size=132)
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"), patch("gba_retry.time.monotonic", Clock().monotonic):
                    _, retries = receive_dump(wire, store, 1, 512, logs.append, Event(), None,
                                              block_size=512, window=1024, compact=True,
                                              crc_repair=True, inline_crc=True, fast_handoff=True)
                self.assertEqual(retries, 0)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 128), retry_reply(0, 0, 128)])
                self.assertEqual(store.contents, {0: payload})
                self.assertEqual(wire.baudrate, 250000)
                self.assertEqual(wire.buffer, b"")
                self.assertIn(f"confirmed={confirmed}", "".join(logs))

    def test_mode38_invalid_marker_preserves_guard(self):
        from gba_retry import complete_gba_fast_finish
        wire = Wire(b"GB2F" + bytes(2))
        with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep") as sleep:
            self.assertFalse(complete_gba_fast_finish(wire, Event(), None))
        self.assertGreater(sleep.call_args.args[0], 0.03)
        self.assertEqual(wire.buffer, b"")

    def test_mode37_negotiation_and_legacy_fallback(self):
        self.assertEqual(retry_window_bytes(37, 512, 524288), 524288)
        self.assertEqual(retry_window_bytes(35, 512, 524288), 262144)
        self.assertEqual(retry_window_bytes(37, 512, 262144), 0)
        self.assertEqual(retry_window_bytes(37, 256, 524288), 0)
        self.assertEqual(retry_window_bytes(37, 1024, 524288), 0)
        self.assertEqual(retry_window_bytes(37, 512, 1048576), 0)
        self.assertEqual(retry_window_bytes(36, 512, 524288), 0)

    def test_mode37_full_window_sparse_retry_partial_tail_and_bounded_writes(self):
        # Cross the 10-bit index rollover, exercise bit 1023, and ensure
        # that the host's 256 KiB storage contract survives a 512 KiB window.
        data = [b"".join(sha256(struct.pack("<IH", i, k)).digest()
                         for k in range(16)) for i in range(1027)]
        initial = []
        for i in range(1024):
            raw = inline_frame(i, 0, data[i])
            if i == 510:
                raw = raw[:123] + raw[124:]
            if i == 1023:
                raw = raw[:-1] + bytes([raw[-1] ^ 1])
            initial.append(raw)
        retry = inline_frame(1023, 1, data[1023]) + inline_frame(0, 1)
        tail = b"".join(inline_frame(i, 0, data[i]) for i in range(1024, 1027))
        wire = ControlWire(frame(0xffffffff, 0xff),
                           [b"".join(initial) + inline_frame(0, 0), retry,
                            tail + inline_frame(1024, 0)], control_size=132)

        class BoundedStore(Store):
            def __init__(self):
                super().__init__()
                self.window_writes = []

            def commit_2m_window(self, handle, offset, payload):
                # The entire first window must be repaired before saving.
                assert 0 < len(payload) <= 262144
                assert len(payload) % 512 == 0
                self.window_writes.append((offset, len(payload), len(wire.writes)))
                for start in range(0, len(payload), 512):
                    self.contents[offset + start] = payload[start:start+512]
                return len(payload)

        store, logs = BoundedStore(), []
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append,
                                      Event(), None, block_size=512, window=1024,
                                      compact=True, crc_repair=True, inline_crc=True)
        self.assertEqual(retries, 1)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 128),
                                      retry_reply(0, 1 << 1023, 128),
                                      retry_reply(1, 0, 128),
                                      retry_reply(0, 0, 128)])
        self.assertEqual(store.window_writes, [(0, 262144, 2), (262144, 262144, 2),
                                               (524288, 1536, 3)])
        self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
        self.assertIn("window_writes=2", "".join(logs))

    def test_mode35_window_and_two_half_windows(self):
        self.assertEqual(retry_window_bytes(35, 512, 262144), 262144)
        self.assertEqual(retry_window_bytes(35, 256, 262144), 0)
        self.assertEqual(retry_window_bytes(35, 512, 131072), 0)
        # Packed absolute indexes cross both the 512 and 1024 boundaries.
        data = [b"".join(sha256(struct.pack("<IH", i, k)).digest()
                         for k in range(16)) for i in range(1025)]
        rounds = []
        for first in (0, 512, 1024):
            frames = []
            for index in range(first, min(first+512, len(data))):
                raw = inline_frame(index, 0, data[index])
                if index in (0, 511, 512, 1023, 1024):
                    at = 6 + index % 512
                    raw = raw[:at] + raw[at+1:]
                frames.append(raw)
            rounds.append(b"".join(frames) + inline_frame(first, 0))
        wire = ControlWire(frame(0xffffffff, 0xff), rounds, control_size=68)
        store, logs = Store(), []
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append, Event(), None,
                                      block_size=512, window=512, compact=True,
                                      crc_repair=True, inline_crc=True)
        self.assertEqual(retries, 0)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 64)] + [retry_reply(0, 0, 64)]*3)
        self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})

    def test_mode35_every_payload_deletion_and_crc_corruption(self):
        data = b"".join(sha256(bytes([k])).digest() for k in range(16))
        original = inline_frame(1536, 0, data)
        seed = binascii.crc_hqx(HEADER.pack(1536, 0, 0), 0xffff)
        for at in range(6, 518):
            short = original[:at] + original[at+1:]
            self.assertEqual(repair.InlineFrames._variants(short, original[:6], seed, 512), {data})
        short = original[:56] + original[57:]
        bad = short[:-1] + bytes([short[-1] ^ 1])
        self.assertEqual(repair.InlineFrames._variants(bad, original[:6], seed, 512), set())

    def test_mode35_separated_deletions_retry_with_64byte_mask(self):
        data = bytes(range(256))*2
        original = inline_frame(0, 0, data)
        wire = ControlWire(frame(0xffffffff, 0xff),
                           [original[:80] + original[81:180] + original[181:] + inline_frame(0, 0),
                            inline_frame(0, 1, data) + inline_frame(0, 1)], control_size=68)
        store = Store()
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, 512, lambda _: None, Event(), None,
                                      block_size=512, window=512, compact=True,
                                      crc_repair=True, inline_crc=True)
        self.assertEqual(retries, 1)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 64), retry_reply(0, 1, 64),
                                      retry_reply(1, 0, 64)])
        self.assertEqual(store.contents, {0: data})

    def test_adjacent_pair_table_and_all_positions(self):
        for value, pair in enumerate(repair.PAIR_VALUES):
            self.assertEqual(binascii.crc_hqx(pair, 0), value)
        for size in (256, 512):
            data = b"".join(sha256(bytes([k])).digest() for k in range(size // 32))
            seed = binascii.crc_hqx(HEADER.pack(1536, 0, 0), 0xffff)
            target, digest = binascii.crc_hqx(data, seed), binascii.crc32(data)
            for pos in range(size - 1):
                self.assertEqual(repair.adjacent_insertions(data[:pos] + data[pos+2:],
                                                           seed, target, digest), {data})

    def test_mode35_adjacent_pair_header_pair_and_mixed_losses(self):
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(16)) for i in range(7)]
        for losses in ({1: (60, 61)}, {0: (0, 4), 2: (5, 100), 6: (516, 517)},
                       {1: (6, 7), 2: (200, 201), 4: (0, 1)}):
            with self.subTest(losses=losses):
                frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
                for i, at in losses.items():
                    frames[i] = bytes(b for j, b in enumerate(frames[i]) if j not in at)
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [b"".join(frames) + inline_frame(0, 0)], control_size=68)
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append, Event(), None,
                                              block_size=512, window=512, compact=True,
                                              crc_repair=True, inline_crc=True)
                self.assertEqual(retries, 0)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 64), retry_reply(0, 0, 64)])
                self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
                self.assertIn(f"double_recovered={len(losses)}", "".join(logs))

    def test_mode35_sparse_retry_round_uses_requested_indexes_and_round_seed(self):
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(16)) for i in range(8)]
        frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
        missing = (1, 4, 7)
        # Two separated losses are not repaired in the initial round.
        for i in missing:
            frames[i] = frames[i][:40] + frames[i][41:200] + frames[i][201:]
        retry = [inline_frame(i, 1, data[i]) for i in missing]
        retry[0] = retry[0][:36] + retry[0][37:]
        retry[2] = retry[2][:100] + retry[2][102:]
        wire = ControlWire(frame(0xffffffff, 0xff),
                           [b"".join(frames) + inline_frame(0, 0),
                            b"".join(retry) + inline_frame(0, 1)], control_size=68)
        store, logs = Store(), []
        with patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, len(data)*512, logs.append, Event(), None,
                                      block_size=512, window=512, compact=True,
                                      crc_repair=True, inline_crc=True)
        self.assertEqual(retries, len(missing))
        mask = sum(1 << i for i in missing)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 64), retry_reply(0, mask, 64),
                                      retry_reply(1, 0, 64)])
        self.assertEqual(store.contents, {i*512: value for i, value in enumerate(data)})
        self.assertIn("retry_recovered=2", "".join(logs))

    def test_inline_crc32_repairs_isolated_adjacent_header_and_leading_loss(self):
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(8)) for i in range(7)]
        for losses in ({1: 6+12}, {1: 6+11, 2: 6+255, 3: 0}, {0: 4}, {6: 6+10}):
            with self.subTest(losses=losses):
                frames = [inline_frame(i, 0, value) for i, value in enumerate(data)]
                for i, at in losses.items():
                    frames[i] = frames[i][:at] + frames[i][at+1:]
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [b"".join(frames) + inline_frame(0, 0)])
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, len(data)*256, logs.append, Event(), None,
                                              block_size=256, window=1024, compact=True,
                                              crc_repair=True, inline_crc=True)
                self.assertEqual(retries, 0)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 128), retry_reply(0, 0, 128)])
                self.assertEqual(store.contents, {i*256: value for i, value in enumerate(data)})
                self.assertIn("digest_queries=0", "".join(logs))

    def test_inline_crc32_rejects_corrupt_digest_and_retries(self):
        data = bytes(range(256))
        original = inline_frame(0, 0, data)
        for bad in (original[:-1] + bytes([original[-1] ^ 1]),
                    original[:12] + original[13:100] + original[101:],
                    original[:-1]):
            with self.subTest(size=len(bad)):
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [bad + inline_frame(0, 0),
                                    inline_frame(0, 1, data) + inline_frame(0, 1)])
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, 256, logs.append, Event(), None,
                                              block_size=256, window=1024, compact=True,
                                              crc_repair=True, inline_crc=True)
                self.assertEqual(retries, 1)
                self.assertEqual(wire.writes, [retry_reply(255, 0, 128), retry_reply(0, 1, 128),
                                               retry_reply(1, 0, 128)])
                self.assertEqual(store.contents, {0: data})

    def test_inline_crc32_checks_both_original_checksums(self):
        data = bytes(range(256))
        original = inline_frame(0, 0, data)
        header = original[:6]
        seed = binascii.crc_hqx(HEADER.pack(0, 0, 0), 0xffff)
        short = original[:40] + original[41:]
        self.assertEqual(repair.InlineFrames._variants(short, header, seed), {data})
        bad_crc16 = short[:-6] + bytes([short[-6] ^ 1]) + short[-5:]
        bad_crc32 = short[:-1] + bytes([short[-1] ^ 1])
        self.assertEqual(repair.InlineFrames._variants(bad_crc16, header, seed), set())
        self.assertEqual(repair.InlineFrames._variants(bad_crc32, header, seed), set())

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
        wire = ControlWire(digest_reply(0, 6, [123, 123]))
        with patch("gba_crc_repair.binascii.crc32", return_value=123):
            self.assertEqual(repair.confirm(wire, 0, options, retry_reply(128, 6, 128),
                                            blocks, Event(), None), (1, None))
        self.assertEqual(blocks, {2: b"one"})

    def test_deferred_candidates_preserve_digest_order_and_query_first(self):
        first = 0
        mask = (1 << 1) | (1 << 3)
        data = bytes(range(256))
        seed = binascii.crc_hqx(HEADER.pack(3, 0, 0), 0xffff)
        target = binascii.crc_hqx(data, seed)
        prepared = {1: (), 3: ((data[:-1], seed, target),)}
        request = retry_reply(128, mask, 128)
        wire = ControlWire(digest_reply(first, mask, [0, binascii.crc32(data)]))
        real_insertions = repair.insertions

        def checked_insertions(*args):
            self.assertEqual(wire.writes, [request])
            return real_insertions(*args)

        blocks = {}
        profile = {"candidate_overlap_us": 0, "digest_wait_us": 0}
        with patch("gba_crc_repair.insertions", side_effect=checked_insertions), patch("gba_crc_repair.time.sleep"):
            result = repair.confirm(wire, first, prepared, request, blocks,
                                    Event(), None, deferred=True, profile=profile)
        self.assertEqual(result, (1, None))
        self.assertEqual(blocks, {3: data})

    def test_validated_window_write_precedes_ack_and_short_write_is_fatal(self):
        from io import BytesIO
        from storage import Storage

        payload = bytes(range(256))
        stream = compact_frame(0, 0, payload) + compact_frame(1, 0, payload) + compact_frame(0, 0)
        for short in (False, True):
            with self.subTest(short=short):
                wire = ControlWire(frame(0xffffffff, 0xff), [stream])
                ready = retry_reply(255, 0, 128)
                class CheckedFile(BytesIO):
                    def write(self, data):
                        self.assert_ready()
                        return super().write(data[:-1] if short else data)
                target = CheckedFile()
                target.assert_ready = lambda: self.assertEqual(wire.writes, [ready])
                store = Storage.__new__(Storage)
                store.handles = {1: {"file": target, "write": True,
                                     "transfer_start": None, "transfer_bytes": 0}}
                progress = []
                store.track_write = lambda entry, count: progress.append(count)
                args = (wire, store, 1, 512, lambda _: None, Event(), None)
                kwargs = dict(block_size=256, window=1024, compact=True, crc_repair=True)
                with patch("gba_retry.time.sleep"):
                    if short:
                        with self.assertRaisesRegex(OSError, "short validated 2M window"):
                            receive_dump(*args, **kwargs)
                        self.assertEqual(wire.writes, [ready])
                        self.assertEqual(progress, [])
                    else:
                        _, retries = receive_dump(*args, **kwargs)
                        self.assertEqual(retries, 0)
                        self.assertEqual(wire.writes, [ready, retry_reply(0, 0, 128)])
                        self.assertEqual(target.getvalue(), payload * 2)
                        self.assertEqual(progress, [512])

    def test_span_repair_adjacent_losses_and_header_deletion(self):
        # The full frame preceding a lost header is also rejected by
        # receive_window's boundary check. Both original CRCs must still
        # be confirmed to save it. Exercise an initial loss as well.
        data = [b"".join(sha256(bytes([i, k])).digest() for k in range(8))
                for i in range(7)]
        for deletions, requested in (
                ({1: 6+11, 2: 6+129, 3: 0}, (1<<1)|(1<<2)|(1<<3)),
                ({2: 4}, (1<<1)|(1<<2)),
                ({0: 6+255}, 1),
                ({0: 0}, 1)):
            with self.subTest(deletions=deletions):
                frames = [compact_frame(i, 0, value) for i, value in enumerate(data)]
                for i, at in deletions.items():
                    frames[i] = frames[i][:at] + frames[i][at+1:]
                indexes = [i for i in range(len(data)) if requested & (1<<i)]
                packet = digest_reply(0, requested, [binascii.crc32(data[i]) for i in indexes])
                wire = ControlWire(frame(0xffffffff, 0xff),
                                   [b"".join(frames) + compact_frame(0, 0), packet])
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, len(data)*256,
                                              logs.append, Event(), None, block_size=256,
                                              window=1024, compact=True, crc_repair=True)
                self.assertEqual(wire.writes[1], retry_reply(128, requested, 128))
                self.assertEqual(wire.writes[2], retry_reply(0, 0, 128))
                self.assertEqual(retries, 0)
                self.assertEqual(store.contents, {i*256: value for i, value in enumerate(data)})

    def test_span_header_repair_still_requires_original_crc16_and_crc32(self):
        data = bytes(range(256))
        good = compact_frame(0, 0, data)
        end = compact_frame(0, 0)
        cap = repair.ShortFrames(1)
        damaged = good[1:]
        cap.append(damaged + end)
        cap.anchors[:] = [-1, len(damaged)]
        prepared = cap.prepare(0, {})
        self.assertEqual(repair.prepared_options(prepared[0]), {data})
        request = retry_reply(128, 1, 128)
        wire = ControlWire(digest_reply(0, 1, [binascii.crc32(data)^1]))
        blocks = {}
        with patch("gba_crc_repair.time.sleep"):
            self.assertEqual(repair.confirm(wire, 0, prepared, request, blocks,
                                            Event(), None, deferred=True), (0, None))
        self.assertEqual(blocks, {})
        cap.raw[len(damaged)-1] ^= 1
        self.assertEqual(cap.prepare(0, {}), {})

    def test_span_rejects_two_byte_loss_and_wrong_header(self):
        data = bytes(range(256))
        good = compact_frame(0, 0, data)
        for bad in (good[2:], b"XXXXX" + good[6:]):
            with self.subTest(length=len(bad)):
                cap = repair.ShortFrames(1)
                cap.append(bad + compact_frame(0, 0))
                cap.anchors[:] = [-1, len(bad)]
                self.assertEqual(cap.prepare(0, {}), {})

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
                wire, store, logs = ControlWire(frame(0xffffffff, 0xff), rounds), Store(), []
                with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, 5*256, logs.append, Event(), None,
                                              block_size=256, window=1024, compact=True, crc_repair=True)
                self.assertEqual(wire.writes[1], retry_reply(128, requested, 128))
                self.assertEqual(wire.writes[2], retry_reply(0, sum(1<<i for i in expected), 128))
                self.assertEqual(retries, len(expected))
                self.assertEqual(store.contents, {i*256: value for i, value in enumerate(data)})
                self.assertIn(f"recovered={2-len(expected)}", "".join(logs))

    def test_empty_candidates_across_two_windows(self):
        payload = bytes(range(256))
        first_window = b"".join(compact_frame(i, 0, payload) for i in range(1024)) + compact_frame(0, 0)
        tail = compact_frame(1024, 0, payload) + compact_frame(1024, 0)
        for legacy in (False, True):
            with self.subTest(legacy=legacy):
                rounds = [first_window]
                if legacy:
                    rounds.append(digest_reply(0, 1, [binascii.crc32(payload)]))
                rounds.append(tail)
                if legacy:
                    rounds.append(digest_reply(1024, 1, [binascii.crc32(payload)]))
                wire = ControlWire(frame(0xffffffff, 0xff), rounds)
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire, store, 1, 1025*256, logs.append, Event(), None,
                                              block_size=256, window=1024, compact=True,
                                              crc_repair=True, legacy_repair=legacy)
                ack = retry_reply(0, 0, 128)
                per_window = [retry_reply(128, 1, 128), ack] if legacy else [ack]
                self.assertEqual(wire.writes, [retry_reply(255, 0, 128)] + per_window*2)
                self.assertFalse(wire.buffer)
                self.assertEqual(len(store.contents), 1025)
                self.assertEqual(store.contents[262144], payload)
                self.assertEqual(retries, 0)
                self.assertIn("queried=0 recovered=0 fallback=0", "".join(logs))

    def test_missing_end_skips_query_and_requests_whole_missing_block(self):
        payload = bytes(range(256))
        wire = ControlWire(frame(0xffffffff, 0xff), [compact_frame(0, 0, payload),
                           compact_frame(0, 1, payload) + compact_frame(0, 1)])
        store = Store()
        with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep"):
            _, retries = receive_dump(wire, store, 1, 256, lambda _: None, Event(), None,
                                      block_size=256, window=1024, compact=True, crc_repair=True)
        self.assertEqual(wire.writes, [retry_reply(255, 0, 128), retry_reply(0, 1, 128),
                                       retry_reply(1, 0, 128)])
        self.assertEqual((retries, store.contents), (1, {0: payload}))

    def test_firmware_fault_is_checked_and_used_only_for_diagnostics(self):
        status = bytes([255, 255, 0, 73, 1, 0x88])
        packet = b"GB2M" + status + struct.pack("<H", binascii.crc_hqx(status, 0xffff))
        self.assertIn("AVR=uart round=0 control_bytes=73", repair.reader_fault(packet))
        self.assertIsNone(repair.reader_fault(packet[:-1]))
        self.assertIsNone(repair.reader_fault(packet[:-1] + bytes([packet[-1] ^ 1])))
        # A valid ROM payload can contain the identical bytes.
        payload = packet + bytes(256-len(packet))
        stream = compact_frame(0, 0, payload) + compact_frame(0, 0)
        wire = ControlWire(frame(0xffffffff, 0xff), [stream])
        store, logs = Store(), []
        with patch("gba_retry.time.sleep"):
            receive_dump(wire, store, 1, 256, logs.append, Event(), None,
                         block_size=256, window=1024, compact=True, crc_repair=True)
        self.assertEqual(store.contents, {0: payload})
        wire = ControlWire(frame(0xffffffff, 0xff), [packet])
        with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep"):
            with self.assertRaises(ProtocolError):
                receive_dump(wire, Store(), 1, 256, logs.append, Event(), None,
                             block_size=256, window=1024, compact=True, crc_repair=True)
        self.assertIn("AVR=uart round=0 control_bytes=73 detail=0x88", "".join(logs))

    def test_failed_window_records_first_silent_round(self):
        wire = ControlWire(frame(0xffffffff, 0xff), [])
        logs = []
        with patch("gba_retry.time.monotonic", Clock().monotonic), patch("gba_retry.time.sleep"):
            with self.assertRaisesRegex(ProtocolError, "retry limit"):
                receive_dump(wire, Store(), 1, 256, logs.append, Event(), None,
                             block_size=256, window=1024, compact=True, crc_repair=True)
        self.assertIn("first_silent=window=0 round=0 received=0", "".join(logs))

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
