"""Tests for the new bounded whole-span repair; no ROM fixtures."""
import binascii
import os
import struct
import threading
import unittest
from unittest.mock import patch

import gba_crc_repair as repair
import gba_native_repair as native
import gba_span_repair as span
from gba_retry import receive_dump, retry_reply
from test_2m_boundary import Event, Store, frame
from test_gba_crc_repair import ControlWire, short_inline_frame
from test_gba_native_repair import payload, damaged, seed_for


def fixture(first=0, round_number=0):
    data = [payload(first+i) for i in range(4)]
    raw = [short_inline_frame(first, round_number, data[0]),
           damaged(first+1, round_number, data[1]),
           short_inline_frame(first+2, round_number, data[2]),
           short_inline_frame(first+3, round_number, data[3])]
    raw[2] = raw[2][:100] + raw[2][101:]
    return data, raw


class SyntheticSolver:
    """Only tests. The live solver never has access to the expected payload."""
    def __init__(self, first=0, round_number=0):
        self.first = first
        self.round = round_number

    def candidates(self, short, seed, target16, target32):
        value = payload(self.first+1)
        if (seed == seed_for(self.first+1, self.round)
                and target16 == binascii.crc_hqx(value, seed)
                and target32 == binascii.crc32(value)
                and short == value[:36]+value[37:196]+value[197:]):
            return 1, value
        return 0, None


class SpanTests(unittest.TestCase):
    def worker(self, solver):
        owner = native.NativeRepair(solver)
        self.addCleanup(owner.close)
        return owner

    def test_unique_partition_requires_native_and_both_crcs(self):
        first, rn = 1024, 3
        data, raw = fixture(first, rn)
        body = raw[1]+raw[2]
        cap = repair.InlineFrames(4, 512, magic=b"GB", round_number=rn)
        cap.raw = bytearray(body)
        self.assertIsNone(cap._inline_span(first, 0, len(body), [1,2], max_loss=2))
        self.assertIsNone(cap._inline_span(first, 0, len(body), [1,2], max_loss=2, verify=True))
        result = span.solve_span(SyntheticSolver(first,rn),body,(first+1,first+2),rn)
        self.assertEqual(result[:2], (1, ((first+1,520,data[1]),(first+2,521,data[2]))))
        bad = body[:-1]+bytes([body[-1]^1])
        self.assertEqual(span.solve_span(SyntheticSolver(first,rn),bad,(first+1,first+2),rn)[0],0)
        # Lost CRC trailer, not a lost payload byte.
        bad = raw[1]+short_inline_frame(first+2,rn,data[2])[:-1]
        self.assertEqual(span.solve_span(SyntheticSolver(first,rn),bad,(first+1,first+2),rn)[0],0)

    def test_budget_and_ambiguous_search_never_accept_partial_path(self):
        _, raw = fixture()
        body = raw[1]+raw[2]
        with patch("gba_span_repair.MAX_NATIVE",0):
            self.assertEqual(span.solve_span(SyntheticSolver(),body,(1,2),0)[:2],(3,()))
        class Ambiguous:
            def candidates(self,*args):
                return 2,None
        self.assertEqual(span.solve_span(Ambiguous(),body,(1,2),0)[:2],(2,()))

    def test_exact_round_span_and_existing_block_consistency(self):
        data, raw = fixture()
        owner = self.worker(SyntheticSolver())
        nr = owner.new_round()
        key = (0,0,3,0,len(raw[0])+len(raw[1])+len(raw[2]))
        nr.offer_span(key,raw[1]+raw[2],(1,2),0,staged=True)
        nr.span_jobs[key][0].result(timeout=2)
        nr.begin_recovery()
        self.assertEqual(nr.resolve_span(key+(1,),{}),([],False))
        self.assertEqual(nr.resolve_span(key,{1:payload(99)}),([],False))
        self.assertEqual(owner.stats["span_errors"],1)
        self.assertEqual(owner.stats["span_blocks"],0)
        next_round = owner.new_round()
        next_round.begin_recovery()
        self.assertEqual(next_round.resolve_span(key,{}),([],False))

    def test_unfinished_span_does_not_block_after_deadline(self):
        _, raw = fixture()
        started, release = threading.Event(),threading.Event()
        def slow(*args):
            started.set()
            release.wait(3)
            return 0,(),0,0
        owner = self.worker(SyntheticSolver())
        nr = owner.new_round()
        try:
            with patch("gba_native_repair.solve_span",slow):
                nr.offer_span((0,),raw[1]+raw[2],(1,2),0,staged=True)
                self.assertTrue(started.wait(2))
                with patch("gba_native_repair.POST_ROUND_BUDGET_NS",0):
                    nr.begin_recovery()
                    self.assertEqual(nr.resolve_span((0,),{}),([],False))
                self.assertEqual(owner.stats["span_late"],1)
                self.assertEqual(owner.stats["span_blocks"],0)
        finally:
            release.set()

    def assert_live(self, solver):
        data, raw = fixture()
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        initial = b"".join(raw)+short_inline_frame(0,0)
        owner = self.worker(solver)
        store, logs = Store(), []
        wire = ControlWire(frame(0xffffffff,0xff),[initial,finish],control_size=132)
        with patch("gba_retry.time.sleep"), patch("gba_native_repair.POST_ROUND_BUDGET_NS",1_000_000_000):
            _, retries = receive_dump(wire,store,1,2048,logs.append,Event(),None,
                block_size=512,window=1024,compact=True,crc_repair=True,inline_crc=True,
                fast_handoff=True,short_header=True,native_repair=owner)
        self.assertEqual(retries,0)
        self.assertEqual(wire.writes,[retry_reply(255,0,128),retry_reply(0,0,128)])
        self.assertEqual(store.contents,{i*512:v for i,v in enumerate(data)})
        self.assertEqual(owner.stats["span_blocks"],2)
        self.assertEqual(owner.stats["span_overlap_blocks"],2)

    def test_live_span_with_simulated_native(self):
        self.assert_live(SyntheticSolver())

    @unittest.skipUnless(os.environ.get("GBA_NATIVE_TEST_DLL"),"native binary not supplied")
    def test_live_span_with_real_native(self):
        self.assert_live(native.Solver(os.environ["GBA_NATIVE_TEST_DLL"]))


if __name__ == "__main__":
    unittest.main()
