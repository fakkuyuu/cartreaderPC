"""Optional Win32 auto-size receive shim for mode 39 only."""
import ctypes
from pathlib import Path
import sys
import time

CAPACITY = 65536
STAT_NAMES = (
    "calls", "bytes", "empty_reads", "empty_queue", "sync_reads", "pending_reads",
    "max_queue", "capped_reads", "comm_error_reads", "comm_error_or",
    "ce_rxover_reads", "ce_overrun_reads", "ce_frame_reads", "ce_rxparity_reads",
    "ce_break_reads", "queue_checks", "readfile_calls", "drain_reads", "drain_bytes",
    "last_error",
)


class NativeRx:
    def __init__(self, wire, library, *, drain=False):
        self.wire = wire  # keep the borrowed handle and OVERLAPPED alive
        self.library = library
        self.drain = bool(drain)
        for name in ("gba_rx_abi", "gba_rx_overlapped_size", "gba_rx_stat_count"):
            fn = getattr(library, name)
            fn.argtypes = []
            fn.restype = ctypes.c_uint32
        if (library.gba_rx_abi() != 2 or library.gba_rx_stat_count() != len(STAT_NAMES)
                or library.gba_rx_overlapped_size() != ctypes.sizeof(wire._overlapped_read)):
            raise ValueError("Native RX ABI mismatch")
        self.handle = wire._port_handle
        self.overlapped = ctypes.byref(wire._overlapped_read)
        self.buffer = ctypes.create_string_buffer(CAPACITY)
        self.counters = (ctypes.c_uint64 * len(STAT_NAMES))()
        self._read = library.gba_rx_read_drain if self.drain else library.gba_rx_read
        self._read.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
                               ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint64)]
        self._read.restype = ctypes.c_int32
        self._cpu_start = time.process_time_ns()

    def read(self):
        n = self._read(self.handle, self.overlapped, self.buffer, CAPACITY, self.counters)
        if n < 0:
            raise OSError(f"Native GBA RX failed: Win32 error {self.counters[-1]}")
        if n > CAPACITY:
            raise OSError("Native GBA RX returned an invalid length")
        # Do not copy the whole 64 KiB buffer for each small read.
        return ctypes.string_at(self.buffer, n) if n else b""

    def profile(self):
        profile = dict(zip(STAT_NAMES, self.counters))
        profile["drain_mode"] = int(self.drain)
        profile["process_cpu_us"] = (time.process_time_ns() - self._cpu_start) // 1000
        return profile


def load_native_rx(wire, *, drain=False):
    if sys.platform != "win32":
        raise OSError("Native GBA RX requires Windows")
    from serial.serialwin32 import Serial
    if (type(wire) is not Serial or not wire.is_open or not wire._port_handle
            or wire._overlapped_read is None or not wire._overlapped_read.hEvent):
        raise ValueError("Native GBA RX requires the open pySerial Win32 backend")
    directory = (Path(sys._MEIPASS) if getattr(sys, "frozen", False)
                 and hasattr(sys, "_MEIPASS") else Path(__file__).resolve().parent)
    library = ctypes.CDLL(str(directory / "gba_native_rx.dll"))
    return NativeRx(wire, library, drain=drain)
