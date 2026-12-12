"""Phase-3 common wide repair: 132-byte ACK, split writes, MD guard."""
import binascii
import struct
import unittest
from hashlib import sha256
from unittest.mock import patch

from gba_retry import (COMMON_WIDE_MODES, COMMON_DIRECT_MD_MODE, retry_window_bytes,
                       receive_dump, retry_reply)
from test_2m_boundary import Event, Store, Wire, frame
from test_gba_crc_repair import ControlWire, short_inline_frame


class WideRepairTests(unittest.TestCase):
    def test_modes(self):
        self.assertEqual(COMMON_WIDE_MODES,{48:"SNES",49:"SNES",51:"N64"})
        for mode in COMMON_WIDE_MODES:
            self.assertEqual(retry_window_bytes(mode,512,524288),524288)
            self.assertEqual(retry_window_bytes(mode,512,65536),0)
            self.assertEqual(retry_window_bytes(mode,256,524288),0)
        self.assertEqual(retry_window_bytes(COMMON_DIRECT_MD_MODE,512,65536),65536)

    def test_md_wide_rejected(self):
        with self.assertRaisesRegex(ValueError,"Invalid common"):
            receive_dump(None,None,1,512,lambda _:None,Event(),None,
                         label="MD",window=1024,common_fast=True,common_repair=True,
                         compact=True,crc_repair=True,inline_crc=True,short_header=True)

    def test_wide_retry_and_split_commit_then_n64_handoff(self):
        data = [sha256(struct.pack("<I",i)).digest()*16 for i in range(1027)]
        raw = [short_inline_frame(i,0,p) for i,p in enumerate(data[:1024])]
        raw[510] = raw[510][:123]+raw[510][124:]
        raw[1023] = raw[1023][:-1]+bytes([raw[1023][-1]^1])
        initial = b"".join(raw)+short_inline_frame(0,0)
        retry = short_inline_frame(1023,1,data[1023])+short_inline_frame(0,1)
        tail = b"".join(short_inline_frame(i,0,data[i]) for i in range(1024,1027))
        tail += short_inline_frame(1024,0)
        n64d = b"N64D"+struct.pack("<H",binascii.crc_hqx(b"N64D",0xffff))
        n64a = b"N64A"+struct.pack("<H",binascii.crc_hqx(b"N64A",0xffff))
        for label in ("SNES","N64"):
            with self.subTest(label=label):
                n64 = label=="N64"
                class HandoffWire(ControlWire):
                    def write(self,payload):
                        if payload.startswith(b"N64A"):
                            return Wire.write(self,payload)
                        return super().write(payload)
                wire = HandoffWire(frame(0xffffffff,0xff),[initial,retry,tail]+([n64d] if n64 else []),control_size=132)
                class Bulk:
                    def __init__(self): self.writes=[]
                    def commit_2m_window(self,handle,offset,payload):
                        self.writes.append((handle,offset,payload,len(wire.writes)))
                        return len(payload)
                store,logs=Bulk(),[]
                with patch("gba_retry.time.sleep"):
                    _,resends=receive_dump(wire,store,1,len(data)*512,logs.append,Event(),None,
                        label=label,window=1024,common_fast=True,common_repair=True,
                        compact=True,crc_repair=True,inline_crc=True,short_header=True,
                        completion_handshake=n64,fallback_before_payload=n64)
                self.assertEqual(resends,1)
                self.assertEqual(wire.writes,[retry_reply(255,0,128),retry_reply(0,1<<1023,128),
                    retry_reply(1,0,128),retry_reply(0,0,128)]+([n64a] if n64 else []))
                self.assertEqual(store.writes,[(1,0,b"".join(data[:512]),2),
                    (1,262144,b"".join(data[512:1024]),2),
                    (1,524288,b"".join(data[1024:]),3)])
                self.assertEqual(wire.baudrate,250000)
                self.assertEqual(wire.timeout,0.125)
                self.assertIn("data_idle_ms=100","".join(logs))
                self.assertIn("end_timeouts=0","".join(logs))


if __name__ == "__main__":
    unittest.main()
