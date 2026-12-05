"""Common 64 KiB transport; synthetic ROMs only."""
import binascii
import struct
import unittest
from unittest.mock import patch

from gba_retry import COMMON_FAST_MODES, receive_dump, retry_reply, retry_window_bytes
from protocol import ProtocolError
from test_2m_boundary import Event, Wire, frame


class BulkStore:
    def __init__(self, wire, fail=False):
        self.wire, self.fail = wire, fail
        self.parts = []
    def commit_2m_window(self, handle, offset, payload):
        self.parts.append((handle, offset, payload, len(self.wire.writes)))
        return 0 if self.fail else len(payload)
    def dispatch(self, *args):
        raise AssertionError("unexpected individual block write")


class CommonFastTests(unittest.TestCase):
    def test_negotiated_windows_and_legacy_modes(self):
        self.assertEqual(COMMON_FAST_MODES, {40:"SNES",41:"SNES",42:"MD",43:"N64"})
        for mode in COMMON_FAST_MODES:
            self.assertEqual(retry_window_bytes(mode,512,65536),65536)
            self.assertEqual(retry_window_bytes(mode,512,32768),0)
            self.assertEqual(retry_window_bytes(mode,256,65536),0)
            self.assertEqual(retry_window_bytes(mode,1024,65536),0)
        for mode in (11,13,14,15):
            self.assertEqual(retry_window_bytes(mode,512,65536),8192)

    def test_wide_retry_partial_window_and_n64_handoff(self):
        data = [struct.pack("<H", i)*256 for i in range(131)]
        missing = (0,16,63,64,127)
        initial = b"".join(frame(i,0,data[i]) for i in range(128) if i not in missing)+frame(0,0)
        retry = b"".join(frame(i,1,data[i]) for i in missing)+frame(0,1)
        tail = b"".join(frame(i,0,data[i]) for i in range(128,131))+frame(128,0)
        marker = b"N64D"
        finish = marker+struct.pack("<H",binascii.crc_hqx(marker,0xffff))
        for label in ("SNES","MD","N64"):
            with self.subTest(label=label):
                n64 = label == "N64"
                wire = Wire(frame(0xffffffff,0xff),[initial,retry,tail]+([finish] if n64 else []))
                store, logs = BulkStore(wire), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire,store,7,len(data)*512,logs.append,Event(),None,
                        block_size=512,window=128,label=label,common_fast=True,
                        completion_handshake=n64,fallback_before_payload=n64)
                self.assertEqual(retries,len(missing))
                expected = [retry_reply(255,0,16),retry_reply(0,sum(1<<i for i in missing),16),
                            retry_reply(1,0,16),retry_reply(0,0,16)]
                if n64:
                    expected.append(b"N64A"+struct.pack("<H",binascii.crc_hqx(b"N64A",0xffff)))
                self.assertEqual(wire.writes,expected)
                self.assertEqual(store.parts,[(7,0,b"".join(data[:128]),2),
                                              (7,65536,b"".join(data[128:]),3)])
                self.assertEqual(wire.baudrate,250000)
                self.assertEqual(wire.timeout,0.125)
                self.assertIn(f"[{label} 2M common fast] active=1 window_writes=2","".join(logs))
                self.assertIn("reply_rounds=3 end_timeouts=0","".join(logs))

    def test_reject_incompatible_mode_before_io(self):
        for kwargs in (dict(label="GBA",window=128),dict(label="MD",window=16),
                       dict(label="N64",window=128),dict(label="SNES",window=128,compact=True)):
            with self.assertRaisesRegex(ValueError,"Invalid common 2M fast mode"):
                receive_dump(None,None,1,512,lambda _:None,Event(),None,common_fast=True,**kwargs)

    def test_bulk_write_failure_does_not_ack(self):
        raw = frame(0,0,bytes(512))+frame(0,0)
        wire = Wire(frame(0xffffffff,0xff),[raw])
        store = BulkStore(wire,True)
        with self.assertRaisesRegex(ProtocolError,"window write failed"):
            receive_dump(wire,store,1,512,lambda _:None,Event(),None,
                         window=128,label="MD",common_fast=True)
        self.assertEqual(wire.writes,[retry_reply(255,0,16)])
        self.assertEqual(wire.baudrate,250000)
        self.assertEqual(wire.timeout,0.125)


if __name__ == "__main__":
    unittest.main()
