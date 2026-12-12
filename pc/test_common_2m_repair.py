"""Common short CRC32 repair mode; no ROM or Windows DLL required."""
import binascii
from hashlib import sha256
import struct
import unittest
from unittest.mock import patch

from gba_retry import COMMON_REPAIR_MODES, receive_dump, retry_reply, retry_window_bytes
from test_2m_boundary import Event, Store, Wire, frame
from test_gba_crc_repair import short_inline_frame


class CommonRepairTests(unittest.TestCase):
    def test_negotiation(self):
        self.assertEqual(COMMON_REPAIR_MODES, {44:"SNES",45:"SNES",46:"MD",47:"N64"})
        for mode in COMMON_REPAIR_MODES:
            self.assertEqual(retry_window_bytes(mode,512,65536),65536)
            for size, cap in ((256,65536),(1024,65536),(512,32768)):
                self.assertEqual(retry_window_bytes(mode,size,cap),0)

    def test_repair_retry_multiple_windows_and_n64_handoff(self):
        data = [b"GB" + b"".join(sha256(struct.pack("<IH",i,k)).digest()
                                for k in range(16))[:510] for i in range(1027)]
        rounds, expected = [], [retry_reply(255,0,16)]
        for first in range(0,len(data),128):
            end = min(first+128,len(data))
            frames = [short_inline_frame(i,0,data[i]) for i in range(first,end)]
            if first == 896:
                # One dropped payload byte: reconstruct by both CRCs.
                frames[40] = frames[40][:123]+frames[40][124:]
                # Bad digest: must retransmit, including high bitmap bit.
                frames[-1] = frames[-1][:-1]+bytes([frames[-1][-1]^1])
            rounds.append(b"".join(frames)+short_inline_frame(first,0))
            if first == 896:
                rounds.append(short_inline_frame(end-1,1,data[end-1])+short_inline_frame(first,1))
                expected.extend((retry_reply(0,1<<127,16),retry_reply(1,0,16)))
            else:
                expected.append(retry_reply(0,0,16))
        finish = b"N64D"+struct.pack("<H",binascii.crc_hqx(b"N64D",0xffff))
        ack = b"N64A"+struct.pack("<H",binascii.crc_hqx(b"N64A",0xffff))
        for label in ("SNES","N64","MD"):
            with self.subTest(label=label):
                n64 = label=="N64"
                wire = Wire(frame(0xffffffff,0xff),rounds+([finish] if n64 else []))
                store, logs = Store(), []
                with patch("gba_retry.time.sleep"):
                    _, retries = receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,
                        block_size=512,window=128,label=label,common_fast=True,common_repair=True,
                        compact=True,crc_repair=True,inline_crc=True,short_header=True,
                        completion_handshake=n64,fallback_before_payload=n64)
                self.assertEqual(retries,1)
                self.assertEqual(wire.writes,expected+([ack] if n64 else []))
                self.assertEqual(store.contents,{i*512:p for i,p in enumerate(data)})
                self.assertEqual(wire.baudrate,250000)
                self.assertEqual(wire.timeout,0.125)
                self.assertIn(f"[{label} 2M CRC32 inline]", "".join(logs))
                self.assertIn("end_timeouts=0","".join(logs))

    def test_native_hybrid_short_common_rounds(self):
        data = [sha256(struct.pack("<I",i)).digest()*16 for i in range(20)]
        raw = b"".join(short_inline_frame(i,0,p) for i,p in enumerate(data))+short_inline_frame(0,0)
        wire = Wire(frame(0xffffffff,0xff),[raw])
        class Hybrid:
            hybrid = True
            def __init__(self):
                self.events = []
                self.active = False
            def prepare_round(self, expected_bytes, round_number):
                assert not wire.writes
                self.events.append((expected_bytes,round_number))
                self.active = True
            def end_payload(self):
                if self.active:
                    assert wire.writes == [retry_reply(255,0,16)]
                    self.active = False
                    self.events.append("end")
            def read(self):
                assert self.active
                return wire.read(32)
            def profile(self):
                return {"packet_timeout_active":int(self.active)}
        reader,store,logs=Hybrid(),Store(),[]
        with patch("gba_retry.time.sleep"):
            receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,
                block_size=512,window=128,label="MD",common_fast=True,common_repair=True,
                compact=True,crc_repair=True,inline_crc=True,short_header=True,native_rx=reader)
        self.assertEqual(reader.events,[(len(raw),0),"end"])
        self.assertEqual(store.contents,{i*512:p for i,p in enumerate(data)})
        self.assertEqual(wire.writes,[retry_reply(255,0,16),retry_reply(0,0,16)])

    def test_refuses_incompatible_modes_before_io(self):
        for label,window,fast,short in (("GBA",128,True,True),("SNES",16,True,True),
                                        ("MD",128,False,True),("N64",128,True,True),
                                        ("SNES",128,True,False)):
            with self.assertRaises(ValueError):
                receive_dump(None,None,1,512,lambda _:None,Event(),None,
                    window=window,label=label,common_fast=fast,common_repair=True,
                    compact=True,crc_repair=True,inline_crc=True,short_header=short)


if __name__ == "__main__":
    unittest.main()
