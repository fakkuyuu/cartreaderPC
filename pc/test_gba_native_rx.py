"""Mode 39 receive shim tests; no Windows device or ROM required."""
import binascii
import ctypes
import struct
import unittest
from unittest.mock import patch

from gba_native_rx import NativeRx, CAPACITY, STAT_NAMES, HYBRID_TAIL_BYTES
from gba_retry import receive_dump, receive_window, retry_reply
from test_2m_boundary import Event, Store, Wire, frame
from test_gba_crc_repair import ControlWire, short_inline_frame
from test_gba_native_repair import payload


class Overlapped(ctypes.Structure):
    _fields_ = [("dummy", ctypes.c_uint64), ("hEvent", ctypes.c_void_p)]


class Call:
    def __init__(self, fn):
        self.fn = fn

    def __call__(self, *args):
        return self.fn(*args)


class FakeLibrary:
    def __init__(self):
        self.gba_rx_abi = Call(lambda: 3)
        self.gba_rx_overlapped_size = Call(lambda: ctypes.sizeof(Overlapped))
        self.gba_rx_stat_count = Call(lambda: len(STAT_NAMES))
        self.gba_rx_read = Call(self.read)
        self.gba_rx_read_drain = Call(self.read_drain)
        self.drain_calls = 0
        self.packet_events = []
        self.fail_begin = self.fail_end = False
        self.gba_rx_timeouts_size = Call(lambda: 20)
        self.gba_rx_packet_begin = Call(self.begin_packet)
        self.gba_rx_packet_end = Call(self.end_packet)
        self.gba_rx_read_packet = Call(self.read_packet)
        self.data = b""
        self.fail = False
        self.too_long = False
        self.addresses = []

    def begin_packet(self, handle, saved, stats):
        self.packet_events.append("begin")
        saved[:] = [0, 0, 20, 7, 91]
        if self.fail_begin:
            stats[-1] = 87
            return -1
        return 0

    def end_packet(self, handle, saved, stats):
        self.packet_events.append("end")
        if list(saved) != [0, 0, 20, 7, 91]:
            raise AssertionError("saved timeouts changed")
        if self.fail_end:
            stats[-1] = 123
            return -1
        return 0

    def read_packet(self, handle, ov, buf, capacity, stats):
        self.packet_events.append("read")
        return self.read(handle, ov, buf, capacity, stats)

    def read_drain(self, handle, ov, buf, capacity, stats):
        self.drain_calls += 1
        return self.read(handle, ov, buf, capacity, stats)

    def read(self, handle, ov, buf, capacity, stats):
        if handle != 7 or capacity != CAPACITY:
            raise AssertionError("incorrect native call")
        self.addresses.append(ctypes.addressof(buf))
        stats[0] += 1
        if self.fail:
            stats[-1] = 995
            return -1
        if self.too_long:
            return capacity+1
        ctypes.memmove(buf, self.data, len(self.data))
        stats[1] += len(self.data)
        return len(self.data)


class BorrowedWire:
    _port_handle = 7
    _overlapped_read = Overlapped(0, 8)


class NativeRxTests(unittest.TestCase):
    def test_reused_buffer_exact_binary_reads_and_errors(self):
        lib = FakeLibrary()
        rx = NativeRx(BorrowedWire(), lib)
        for value in (b"\x00\x01\xff", b"", bytes(range(256))*16, b"GB\x00"):
            lib.data = value
            self.assertEqual(rx.read(), value)
        self.assertEqual(len(set(lib.addresses)), 1)
        self.assertEqual(rx.profile()["calls"], 4)
        self.assertEqual(rx.profile()["bytes"], 4102)
        lib.fail = True
        with self.assertRaisesRegex(OSError, "995"):
            rx.read()
        lib.fail = False
        lib.too_long = True
        with self.assertRaisesRegex(OSError, "invalid length"):
            rx.read()

    def test_drain_selection_and_profile(self):
        for drain in (False, True):
            lib = FakeLibrary()
            lib.data = bytes(range(32))
            rx = NativeRx(BorrowedWire(), lib, drain=drain)
            self.assertEqual(rx.read(), lib.data)
            self.assertEqual(lib.drain_calls, int(drain))
            profile = rx.profile()
            self.assertEqual(profile["drain_mode"], int(drain))
            self.assertEqual(profile["calls"], 1)
            self.assertEqual(profile["bytes"], 32)
            self.assertGreaterEqual(profile["process_cpu_us"], 0)

    def test_packet_timeout_lifecycle_and_selection(self):
        lib = FakeLibrary()
        lib.data = bytes(range(32))
        rx = NativeRx(BorrowedWire(), lib, drain=True, packet32=True)
        with self.assertRaisesRegex(RuntimeError, "outside payload"):
            rx.read()
        rx.begin_payload()
        rx.begin_payload()
        self.assertEqual(rx.read(), lib.data)
        self.assertEqual(rx.profile()["packet_timeout_active"], 1)
        rx.end_payload()
        rx.end_payload()
        self.assertEqual(lib.packet_events, ["begin", "read", "end"])
        self.assertEqual(lib.drain_calls, 0)
        self.assertEqual(rx.profile()["packet32_mode"], 1)
        self.assertEqual(rx.profile()["packet_timeout_active"], 0)
        self.assertEqual(rx.profile()["drain_mode"], 0)
        with self.assertRaisesRegex(RuntimeError, "outside payload"):
            rx.read()

    def test_hybrid_tail_retry_and_next_window(self):
        lib = FakeLibrary()
        rx = NativeRx(BorrowedWire(), lib, drain=True, packet32=True, hybrid=True)
        with self.assertRaisesRegex(RuntimeError, "before round"):
            rx.read()
        rx.prepare_round(10000, 0)
        lib.data = b"a" * (10000 - HYBRID_TAIL_BYTES)
        self.assertEqual(rx.read(), lib.data)
        self.assertEqual(rx.profile()["packet_timeout_active"], 1)
        lib.data = b"b" * 32
        self.assertEqual(rx.read(), lib.data)
        self.assertEqual(lib.packet_events, ["begin", "read", "end"])
        self.assertEqual(lib.drain_calls, 1)
        rx.prepare_round(534534, 1)
        rx.read()
        rx.prepare_round(2 * HYBRID_TAIL_BYTES, 0)
        rx.read()
        rx.prepare_round(10000, 0)
        rx.read()
        rx.end_payload()
        self.assertEqual(lib.packet_events, ["begin", "read", "end", "begin", "read", "end"])
        profile = rx.profile()
        self.assertEqual(profile["hybrid_mode"], 1)
        self.assertEqual(profile["packet32_mode"], 0)
        self.assertEqual(profile["packet_timeout_active"], 0)
        self.assertEqual(profile["hybrid_packet_rounds"], 2)
        self.assertEqual(profile["hybrid_drain_rounds"], 2)
        self.assertEqual(profile["hybrid_tail_switches"], 1)
        self.assertEqual(profile["hybrid_packet_calls"], 2)
        self.assertEqual(profile["hybrid_drain_calls"], 3)
        self.assertEqual(profile["hybrid_packet_bytes"], 10000-HYBRID_TAIL_BYTES+32)
        self.assertEqual(profile["hybrid_drain_bytes"], 96)

    def test_hybrid_read_and_restore_failure(self):
        lib = FakeLibrary()
        rx = NativeRx(BorrowedWire(), lib, hybrid=True)
        rx.prepare_round(10000, 0)
        lib.fail = True
        with self.assertRaisesRegex(OSError, "995"):
            rx.read()
        self.assertEqual(rx.profile()["hybrid_packet_calls"], 1)
        lib.fail_end = True
        with self.assertRaisesRegex(OSError, "restore failed.*123"):
            rx.end_payload()
        self.assertEqual(rx.profile()["packet_timeout_active"], 1)
        lib.fail_end = False
        rx.end_payload()
        self.assertEqual(rx.profile()["packet_timeout_active"], 0)

    def test_packet_timeout_setup_and_restore_errors(self):
        lib = FakeLibrary()
        rx = NativeRx(BorrowedWire(), lib, packet32=True)
        lib.fail_begin = True
        with self.assertRaisesRegex(OSError, "setup failed.*87"):
            rx.begin_payload()
        rx.end_payload()
        self.assertEqual(lib.packet_events, ["begin"])
        lib.fail_begin = False
        rx.begin_payload()
        lib.fail_end = True
        with self.assertRaisesRegex(OSError, "restore failed.*123"):
            rx.end_payload()
        self.assertEqual(rx.profile()["packet_timeout_active"], 1)
        lib.fail_end = False
        rx.end_payload()
        self.assertEqual(rx.profile()["packet_timeout_active"], 0)

    def test_packet_timeout_abi_mismatch(self):
        lib = FakeLibrary()
        lib.gba_rx_timeouts_size = Call(lambda: 1)
        with self.assertRaisesRegex(ValueError, "COMMTIMEOUTS ABI mismatch"):
            NativeRx(BorrowedWire(), lib, packet32=True)

    def test_old_dll_abi_refused(self):
        lib = FakeLibrary()
        lib.gba_rx_abi = Call(lambda: 2)
        with self.assertRaisesRegex(ValueError, "ABI mismatch"):
            NativeRx(BorrowedWire(), lib, drain=True)
        self.assertFalse(lib.addresses)

    def test_abi_mismatch_refused_before_read(self):
        lib = FakeLibrary()
        lib.gba_rx_overlapped_size = Call(lambda: 1)
        with self.assertRaisesRegex(ValueError, "ABI mismatch"):
            NativeRx(BorrowedWire(), lib)
        self.assertFalse(lib.addresses)

    def test_native_source_uses_identical_frame_parser(self):
        data = [payload(i) for i in range(3)]
        bad = short_inline_frame(1, 0, data[1])
        bad = bad[:40]+bad[41:]
        raw = (short_inline_frame(0,0,data[0])+bad+
               short_inline_frame(2,0,data[2])+short_inline_frame(0,0))
        # With no repair capture, only the intact block followed by the
        # authentic end marker is certain to survive. Compare exact parser
        # decisions against the ordinary receive path, not hard-coded guesses.
        original = {}
        options = dict(compact=True, inline_crc=True, short_header=True, requested_mask=7)
        expected = receive_window(Wire(raw),0,3,0,original,Event(),None,512,**options)
        class NoPythonReads:
            def read(self,*args):
                raise AssertionError("unexpected Python serial read")
            @property
            def in_waiting(self):
                raise AssertionError("unexpected Python queue check")
        for sizes in ((31,), (1, 31), (32,), (1, 1, 64), (65536,)):
            source = Wire(raw)
            native = {}
            calls = iter(sizes * (len(raw) + 1))

            def read_chunk():
                return source.read(next(calls))

            actual = receive_window(NoPythonReads(),0,3,0,native,Event(),None,512,
                                    read_chunk=read_chunk,**options)
            self.assertEqual(actual, expected)
            self.assertEqual(native, original)
            self.assertTrue(actual[1])
            self.assertEqual(native[2], data[2])

    def test_live_native_read_preserves_ack_and_rom_bytes(self):
        data = payload(0)
        raw = short_inline_frame(0,0,data)+short_inline_frame(0,0)
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        results = []
        for active in (False, True):
            wire = ControlWire(frame(0xffffffff,0xff),[raw,finish],control_size=132)
            class MockNative:
                def __init__(self):
                    self.calls = self.bytes = 0
                def read(self):
                    self.calls += 1
                    chunk = wire.read(min(31, wire.in_waiting or 1))
                    self.bytes += len(chunk)
                    return chunk
                def profile(self):
                    return {"calls":self.calls,"bytes":self.bytes}
            reader = MockNative() if active else None
            store, logs = Store(), []
            with patch("gba_retry.time.sleep"):
                _, retries = receive_dump(wire,store,1,512,logs.append,Event(),None,
                    block_size=512,window=1024,compact=True,crc_repair=True,inline_crc=True,
                    fast_handoff=True,short_header=True,native_rx=reader)
            results.append((retries,wire.writes,store.contents))
            self.assertIn("[GBA 2M host interval]", "".join(logs))
            self.assertIn(f"[GBA 2M native RX] active={int(active)}", "".join(logs))
            self.assertEqual(wire.baudrate,250000)
            self.assertEqual(wire.timeout,0.125)
            if active:
                self.assertEqual(reader.bytes,len(raw))
                self.assertGreater(reader.calls,1)
        self.assertEqual(results[0],results[1])
        self.assertEqual(results[1],(0,[retry_reply(255,0,128),retry_reply(0,0,128)],{0:data}))

    def test_packet_timeout_restored_before_final_ack_and_on_failure(self):
        data = payload(0)
        raw = short_inline_frame(0,0,data)+short_inline_frame(0,0)
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        for fail in (False, True):
            with self.subTest(fail=fail):
                wire = ControlWire(frame(0xffffffff,0xff),[raw,finish],control_size=132)
                class PacketReader:
                    packet32 = True
                    active = False
                    def __init__(self):
                        self.events = []
                    def begin_payload(self):
                        if self.active or wire.writes:
                            raise AssertionError("setup must precede ready ACK")
                        self.active = True
                        self.events.append("begin")
                    def end_payload(self):
                        if self.active:
                            if wire.writes != [retry_reply(255,0,128)]:
                                raise AssertionError("restore must precede final ACK")
                            self.events.append("end")
                            self.active = False
                    def read(self):
                        if not self.active or len(wire.writes) != 1:
                            raise AssertionError("packet read outside payload")
                        if fail:
                            raise OSError("injected read failure")
                        return wire.read(32)
                    def profile(self):
                        return {"packet_timeout_active": int(self.active)}
                reader, store, logs = PacketReader(), Store(), []
                args = dict(block_size=512,window=1024,compact=True,crc_repair=True,
                            inline_crc=True,fast_handoff=True,short_header=True,native_rx=reader)
                with patch("gba_retry.time.sleep"):
                    if fail:
                        with self.assertRaisesRegex(OSError, "injected"):
                            receive_dump(wire,store,1,512,logs.append,Event(),None,**args)
                    else:
                        _, retries = receive_dump(wire,store,1,512,logs.append,Event(),None,**args)
                        self.assertEqual(retries, 0)
                        self.assertEqual(store.contents, {0:data})
                        self.assertEqual(wire.writes, [retry_reply(255,0,128),retry_reply(0,0,128)])
                self.assertFalse(reader.active)
                self.assertEqual(reader.events, ["begin","end"])
                self.assertEqual(wire.baudrate,250000)
                self.assertEqual(wire.timeout,0.125)

    def test_hybrid_receive_dump_prepares_round_before_ack(self):
        data = [payload(i) for i in range(20)]
        raw = b"".join(short_inline_frame(i,0,value) for i,value in enumerate(data))
        raw += short_inline_frame(0,0)
        finish = b"GB2F"+struct.pack("<H",binascii.crc_hqx(b"GB2F",0xffff))
        for fail in (False, True):
            with self.subTest(fail=fail):
                wire = ControlWire(frame(0xffffffff,0xff),[raw,finish],control_size=132)
                class WireLibrary(FakeLibrary):
                    def begin_packet(self, handle, saved, stats):
                        if wire.writes:
                            raise AssertionError("setup must precede ready ACK")
                        return super().begin_packet(handle,saved,stats)
                    def end_packet(self, handle, saved, stats):
                        if wire.writes != [retry_reply(255,0,128)]:
                            raise AssertionError("restore must precede final ACK")
                        return super().end_packet(handle,saved,stats)
                    def read(self, handle, ov, buf, capacity, stats):
                        self.data = wire.read(32)
                        return super().read(handle,ov,buf,capacity,stats)
                lib = WireLibrary()
                lib.fail = fail
                reader = NativeRx(BorrowedWire(),lib,hybrid=True)
                store, logs = Store(), []
                args = dict(block_size=512,window=1024,compact=True,crc_repair=True,
                            inline_crc=True,fast_handoff=True,short_header=True,native_rx=reader)
                with patch("gba_retry.time.sleep"):
                    if fail:
                        with self.assertRaisesRegex(OSError, "995"):
                            receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,**args)
                    else:
                        _, retries = receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,**args)
                        self.assertEqual(retries, 0)
                        self.assertEqual(store.contents, {i*512:value for i,value in enumerate(data)})
                        self.assertEqual(wire.writes, [retry_reply(255,0,128),retry_reply(0,0,128)])
                        self.assertEqual(reader.profile()["hybrid_tail_switches"],1)
                        self.assertGreater(reader.profile()["hybrid_drain_calls"],0)
                        self.assertEqual(reader.profile()["bytes"],len(raw))
                self.assertEqual(reader.profile()["packet_timeout_active"],0)
                self.assertEqual(lib.packet_events[0],"begin")
                self.assertEqual(lib.packet_events[-1],"end")
                self.assertEqual(wire.baudrate,250000)
                self.assertEqual(wire.timeout,0.125)

    def test_non_mode39_rejected_before_native_io(self):
        with self.assertRaisesRegex(ValueError,"requires mode 39"):
            receive_dump(None,None,1,512,lambda _:None,Event(),None,native_rx=object())
        with self.assertRaisesRegex(ValueError,"requires mode 39"):
            receive_window(None,0,1,0,{},Event(),None,512,read_chunk=lambda:b"")


if __name__ == "__main__":
    unittest.main()
