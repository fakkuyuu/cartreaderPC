"""Native repair integration: worker results are proposals, never direct writes."""
import binascii
from hashlib import sha256
import os
import struct
import threading
import unittest
from unittest.mock import patch

import gba_crc_repair as repair
import gba_native_repair as native
from gba_retry import HEADER, receive_dump, retry_reply
from test_2m_boundary import Event, Store, frame
from test_gba_crc_repair import ControlWire, short_inline_frame


def payload(index):
    return b"".join(sha256(struct.pack("<IH", index, k)).digest()
                    for k in range(16))


def damaged(index, round_number, value):
    raw = short_inline_frame(index, round_number, value)
    return raw[:40] + raw[41:200] + raw[201:]


def seed_for(index, round_number):
    return binascii.crc_hqx(HEADER.pack(index, round_number, 0), 0xffff)


class KnownSolver:
    def __init__(self, value, status=1):
        self.value = value
        self.status = status
        self.calls = []

    def candidates(self, short, seed, target16, target32):
        self.calls.append((short, seed, target16, target32))
        return self.status, self.value


class NativeTests(unittest.TestCase):
    def worker(self, solver):
        owner = native.NativeRepair(solver)
        self.addCleanup(owner.close)
        return owner

    def test_staged_proposal_requires_matching_span_and_recovery(self):
        first = 1024
        data = [payload(first+i) for i in range(3)]
        raw = [short_inline_frame(first, 0, data[0]),
               damaged(first+1, 0, data[1]),
               short_inline_frame(first+2, 0, data[2])]
        solver = KnownSolver(data[1])
        owner = self.worker(solver)
        nr = owner.new_round()
        cap = repair.InlineFrames(3, 512, magic=b"GB", native=nr)
        cap.append(b"".join(raw) + short_inline_frame(first, 0))
        cap.anchors[0] = 0
        cap.observe_anchor(first, 0)
        cap.anchors[2] = len(raw[0])+len(raw[1])
        cap.observe_anchor(first, 2)
        cap.anchors[3] = sum(map(len, raw))
        self.assertEqual(len(nr.jobs), 1)
        (key, index), (future, staged) = next(iter(nr.jobs.items()))
        self.assertTrue(staged)
        self.assertEqual(index, first+1)
        future.result(timeout=2)
        blocks = {first: data[0], first+2: data[2]}
        self.assertNotIn(first+1, blocks)
        nr.begin_recovery()
        self.assertEqual(nr.resolve(key+(99,), index, set()), set())
        self.assertEqual(cap.recover(first, blocks), (1, 1))
        self.assertEqual(blocks, {first+i:v for i,v in enumerate(data)})
        self.assertEqual(solver.calls, [(raw[1][4:-6], seed_for(first+1,0),
                                        int.from_bytes(raw[1][-6:-4],"little"),
                                        int.from_bytes(raw[1][-4:],"little"))])
        self.assertEqual(owner.stats["recovered"], 1)
        self.assertEqual(owner.stats["overlap_recovered"], 1)
        self.assertEqual(cap.double_recovered, 1)

    def test_legacy_matches_never_trigger_native_search(self):
        data = payload(3)
        raw = damaged(3, 0, data)
        solver = KnownSolver(data)
        owner = self.worker(solver)
        nr = owner.new_round()
        nr.offer((0,), 3, raw, raw[:4], seed_for(3,0), {data}, staged=True)
        nr.offer((1,), 3, raw+b"x", raw[:4], seed_for(3,0), set(), staged=True)
        nr.offer((2,), 3, raw, b"GB\x00\x00", seed_for(3,0), set(), staged=True)
        self.assertFalse(nr.jobs)
        self.assertEqual(solver.calls, [])
        self.assertEqual(nr.resolve((0,),3,{data}), {data})

    def test_wrong_crc_ambiguous_no_match_and_worker_failure_fall_back(self):
        data = payload(4)
        raw = damaged(4, 0, data)
        for status, value, counter in ((1, payload(5), "errors"),
                                       (2, None, "ambiguous"),
                                       (0, None, "no_match"),
                                       (7, None, "errors")):
            with self.subTest(status=status):
                owner = self.worker(KnownSolver(value, status))
                nr = owner.new_round()
                nr.offer((0,),4,raw,raw[:4],seed_for(4,0),set(),staged=True)
                nr.jobs[((0,),4)][0].result(timeout=2)
                nr.begin_recovery()
                self.assertEqual(nr.resolve((0,),4,set()), set())
                self.assertEqual(owner.stats[counter], 1)
                self.assertEqual(owner.stats["recovered"], 0)

    def test_pending_limit_and_late_result_never_cross_rounds(self):
        data = payload(6)
        raw = damaged(6, 0, data)
        started, release = threading.Event(), threading.Event()

        class Slow:
            def candidates(self, *args):
                started.set()
                if not release.wait(3):
                    raise RuntimeError("test worker timed out")
                return 1, data

        owner = self.worker(Slow())
        nr = owner.new_round()
        try:
            for i in range(native.MAX_PENDING+1):
                nr.offer((i,),6,raw,raw[:4],seed_for(6,0),set(),staged=True)
            self.assertTrue(started.wait(2))
            self.assertEqual(owner.stats["submitted"], native.MAX_PENDING)
            self.assertEqual(owner.stats["busy"], 1)
            with patch("gba_native_repair.POST_ROUND_BUDGET_NS", 0):
                nr.begin_recovery()
                self.assertEqual(nr.resolve((0,),6,set()), set())
            self.assertEqual(owner.stats["late"], 1)
            next_round = owner.new_round()
            next_round.begin_recovery()
            self.assertFalse(nr.jobs)
            self.assertEqual(next_round.resolve((0,),6,set()), set())
            self.assertEqual(owner.stats["recovered"], 0)
        finally:
            release.set()

    def test_mode39_native_recovery_changes_only_retry_mask(self):
        self.assert_mode39_native_recovery(KnownSolver(payload(1)))

    def assert_mode39_native_recovery(self, solver):
        data = [payload(i) for i in range(3)]
        initial = short_inline_frame(0,0,data[0])+damaged(1,0,data[1])
        initial += short_inline_frame(2,0,data[2])+short_inline_frame(0,0)
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        owner = self.worker(solver)
        wire = ControlWire(frame(0xffffffff,0xff), [initial,finish], control_size=132)
        store, logs = Store(), []
        # Enlarge just the test deadline to avoid scheduling-dependent tests;
        # the real deadline and queue bound are tested independently.
        with patch("gba_retry.time.sleep"), patch("gba_native_repair.POST_ROUND_BUDGET_NS", 1_000_000_000):
            _, retries = receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,
                block_size=512,window=1024,compact=True,crc_repair=True,inline_crc=True,
                fast_handoff=True,short_header=True,native_repair=owner)
        self.assertEqual(retries,0)
        self.assertEqual(wire.writes,[retry_reply(255,0,128),retry_reply(0,0,128)])
        self.assertEqual(store.contents,{i*512:v for i,v in enumerate(data)})
        self.assertIn("[GBA 2M native double] active=1", "".join(logs))
        self.assertEqual(owner.stats["recovered"],1)

    def test_mode39_native_failure_preserves_normal_retry(self):
        data = payload(0)
        initial = damaged(0,0,data)+short_inline_frame(0,0)
        retry = short_inline_frame(0,1,data)+short_inline_frame(0,1)
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        owner = self.worker(KnownSolver(None,2))
        wire = ControlWire(frame(0xffffffff,0xff), [initial,retry,finish], control_size=132)
        store = Store()
        with patch("gba_retry.time.sleep"), patch("gba_native_repair.POST_ROUND_BUDGET_NS",1_000_000_000):
            _, retries = receive_dump(wire,store,1,512,lambda _:None,Event(),None,
                block_size=512,window=1024,compact=True,crc_repair=True,inline_crc=True,
                fast_handoff=True,short_header=True,native_repair=owner)
        self.assertEqual(retries,1)
        self.assertEqual(wire.writes,[retry_reply(255,0,128),retry_reply(0,1,128),retry_reply(1,0,128)])
        self.assertEqual(store.contents,{0:data})
        self.assertEqual(owner.stats["ambiguous"],1)

    @unittest.skipUnless(os.environ.get("GBA_NATIVE_TEST_DLL"), "native binary not supplied")
    def test_real_solver_exhaustive_synthetic_cases(self):
        from replay_gba_double_loss import self_test
        result = self_test(native.Solver(os.environ["GBA_NATIVE_TEST_DLL"]))
        self.assertEqual(result["cases"],1025)
        self.assertEqual(result["unique_correct"]+result["ambiguous"],1025)
        self.assert_mode39_native_recovery(native.Solver(os.environ["GBA_NATIVE_TEST_DLL"]))


if __name__ == "__main__":
    unittest.main()
