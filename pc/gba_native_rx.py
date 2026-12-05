"""Optional Win32 auto-size receive shim for mode 39 only."""
import ctypes
from pathlib import Path
import sys
import time

CAPACITY = 65536
HYBRID_TAIL_BYTES = 4096
STAT_NAMES = (
    "calls", "bytes", "empty_reads", "empty_queue", "sync_reads", "pending_reads",
    "max_queue", "capped_reads", "comm_error_reads", "comm_error_or",
    "ce_rxover_reads", "ce_overrun_reads", "ce_frame_reads", "ce_rxparity_reads",
    "ce_break_reads", "queue_checks", "readfile_calls", "drain_reads", "drain_bytes",
    "last_error",
)


class NativeRx:
    def __init__(self, wire, library, *, drain=False, packet32=False, hybrid=False):
        self.wire = wire  # keep the borrowed handle and OVERLAPPED alive
        self.library = library
        self.hybrid = bool(hybrid)
        self.packet32 = bool(packet32) and not self.hybrid
        self.drain = bool(drain) and not (self.packet32 or self.hybrid)
        self._packet_active = False
        self._remaining = None
        self._packet_calls = self._packet_bytes = 0
        self._packet_rounds = self._drain_rounds = self._tail_switches = 0
        for name in ("gba_rx_abi", "gba_rx_overlapped_size", "gba_rx_stat_count"):
            fn = getattr(library, name)
            fn.argtypes = []
            fn.restype = ctypes.c_uint32
        if (library.gba_rx_abi() != 3 or library.gba_rx_stat_count() != len(STAT_NAMES)
                or library.gba_rx_overlapped_size() != ctypes.sizeof(wire._overlapped_read)):
            raise ValueError("Native RX ABI mismatch")
        self.handle = wire._port_handle
        self.overlapped = ctypes.byref(wire._overlapped_read)
        self.buffer = ctypes.create_string_buffer(CAPACITY)
        self.counters = (ctypes.c_uint64 * len(STAT_NAMES))()
        self._read = (library.gba_rx_read_packet if self.packet32 else
                      library.gba_rx_read_drain if self.drain or self.hybrid else library.gba_rx_read)
        readers = [self._read]
        if self.hybrid:
            self._drain_read = self._read
            self._packet_read = library.gba_rx_read_packet
            readers.append(self._packet_read)
        for fn in readers:
            fn.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                           ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint64)]
            fn.restype = ctypes.c_int32
        if self.packet32 or self.hybrid:
            # COMMTIMEOUTS is five DWORDs, with native DWORD alignment.
            self._saved_timeouts = (ctypes.c_uint32 * 5)()
            library.gba_rx_timeouts_size.argtypes = []
            library.gba_rx_timeouts_size.restype = ctypes.c_uint32
            if library.gba_rx_timeouts_size() != ctypes.sizeof(self._saved_timeouts):
                raise ValueError("Native RX COMMTIMEOUTS ABI mismatch")
            self._begin_packet = library.gba_rx_packet_begin
            self._end_packet = library.gba_rx_packet_end
            for fn in (self._begin_packet, self._end_packet):
                fn.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32),
                               ctypes.POINTER(ctypes.c_uint64)]
                fn.restype = ctypes.c_int32
        self._cpu_start = time.process_time_ns()

    def begin_payload(self):
        if not (self.packet32 or self.hybrid) or self._packet_active:
            return
        if self._begin_packet(self.handle, self._saved_timeouts, self.counters) != 0:
            raise OSError(f"Native GBA RX timeout setup failed: Win32 error {self.counters[-1]}")
        self._packet_active = True
        if self.hybrid:
            self._read = self._packet_read
            self._start_calls = self.counters[0]
            self._start_bytes = self.counters[1]

    def end_payload(self):
        if not self._packet_active:
            return
        if self._end_packet(self.handle, self._saved_timeouts, self.counters) != 0:
            raise OSError(f"Native GBA RX timeout restore failed: Win32 error {self.counters[-1]}")
        self._packet_active = False
        if self.hybrid:
            self._packet_calls += self.counters[0] - self._start_calls
            self._packet_bytes += self.counters[1] - self._start_bytes
            self._read = self._drain_read

    def prepare_round(self, expected_bytes, round_number):
        """Select before the ACK that releases a mode-39 payload round."""
        if not self.hybrid:
            raise RuntimeError("Round selection requires hybrid RX")
        self._remaining = expected_bytes
        if round_number == 0 and expected_bytes > 2 * HYBRID_TAIL_BYTES:
            self.begin_payload()
            self._packet_rounds += 1
        else:
            self.end_payload()
            self._drain_rounds += 1

    def read(self):
        if self.packet32 and not self._packet_active:
            raise RuntimeError("Native packet RX outside payload interval")
        if self.hybrid:
            if self._remaining is None:
                raise RuntimeError("Native hybrid RX before round selection")
            if self._packet_active and self._remaining <= HYBRID_TAIL_BYTES:
                self.end_payload()
                self._tail_switches += 1
        n = self._read(self.handle, self.overlapped, self.buffer, CAPACITY, self.counters)
        if n < 0:
            raise OSError(f"Native GBA RX failed: Win32 error {self.counters[-1]}")
        if n > CAPACITY:
            raise OSError("Native GBA RX returned an invalid length")
        if self.hybrid and self._packet_active:
            self._remaining -= n
        # Do not copy the whole 64 KiB buffer for each small read.
        return ctypes.string_at(self.buffer, n) if n else b""

    def profile(self):
        profile = dict(zip(STAT_NAMES, self.counters))
        profile["drain_mode"] = int(self.drain)
        profile["packet32_mode"] = int(self.packet32)
        profile["hybrid_mode"] = int(self.hybrid)
        profile["packet_timeout_ms"] = int(self.packet32 or self.hybrid)
        profile["packet_timeout_active"] = int(self._packet_active)
        if self.hybrid:
            packet_calls = self._packet_calls
            packet_bytes = self._packet_bytes
            if self._packet_active:
                packet_calls += self.counters[0] - self._start_calls
                packet_bytes += self.counters[1] - self._start_bytes
            profile.update(hybrid_tail_bytes=HYBRID_TAIL_BYTES,
                           hybrid_packet_rounds=self._packet_rounds,
                           hybrid_drain_rounds=self._drain_rounds,
                           hybrid_tail_switches=self._tail_switches,
                           hybrid_packet_calls=packet_calls,
                           hybrid_packet_bytes=packet_bytes,
                           hybrid_drain_calls=self.counters[0] - packet_calls,
                           hybrid_drain_bytes=self.counters[1] - packet_bytes)
        profile["process_cpu_us"] = (time.process_time_ns() - self._cpu_start) // 1000
        return profile


def load_native_rx(wire, *, drain=False, packet32=False, hybrid=False):
    if sys.platform != "win32":
        raise OSError("Native GBA RX requires Windows")
    from serial.serialwin32 import Serial
    if (type(wire) is not Serial or not wire.is_open or not wire._port_handle
            or wire._overlapped_read is None or not wire._overlapped_read.hEvent):
        raise ValueError("Native GBA RX requires the open pySerial Win32 backend")
    directory = (Path(sys._MEIPASS) if getattr(sys, "frozen", False)
                 and hasattr(sys, "_MEIPASS") else Path(__file__).resolve().parent)
    library = ctypes.CDLL(str(directory / "gba_native_rx.dll"))
    return NativeRx(wire, library, drain=drain, packet32=packet32, hybrid=hybrid)
