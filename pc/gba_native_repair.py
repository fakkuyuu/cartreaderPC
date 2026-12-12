"""Optional mode-39 native repair; all serial I/O stays on the receiver thread.

A single worker runs the exhaustive dual-CRC solver without the GIL (CDLL).
A result is a proposal, keyed to one authenticated span in one round.
Only the original receiver may accept a completed, unique proposal.
"""
import binascii
from concurrent.futures import ThreadPoolExecutor, TimeoutError
import ctypes
from pathlib import Path
import sys
import threading
import time

from gba_span_repair import solve_span, MAX_FRAMES, FRAME

MAX_PENDING = 8
POST_ROUND_BUDGET_NS = 4_000_000
_LOAD_LOCK = threading.Lock()


class Solver:
    def __init__(self, library):
        self.library = ctypes.CDLL(str(Path(library).resolve()))
        init = self.library.gba_repair_init
        init.argtypes = []
        init.restype = ctypes.c_int
        started = time.perf_counter_ns()
        if init() != 1:
            raise RuntimeError("CRC projection initialization failed")
        self.init_us = (time.perf_counter_ns() - started) // 1000
        self.solve = self.library.gba_repair_two
        self.solve.argtypes = [ctypes.c_char_p, ctypes.c_uint16, ctypes.c_uint16,
                               ctypes.c_uint32, ctypes.c_void_p]
        self.solve.restype = ctypes.c_int

    def candidates(self, short, seed, target16, target32):
        if len(short) != 510:
            raise ValueError("Expected exactly 510 received payload bytes")
        out = ctypes.create_string_buffer(512)
        result = self.solve(short, seed, target16, target32, out)
        if result not in (0, 1, 2):
            raise RuntimeError(f"Solver failure: {result}")
        if result == 1:
            value = out.raw
            if (binascii.crc_hqx(value, seed) != target16 or
                    binascii.crc32(value) != target32):
                raise RuntimeError("Native result failed independent Python CRC verification")
            return result, value
        return result, None


def load_solver():
    # Use only the explicitly packaged binary or the adjacent source-build
    # binary. Do not search PATH or a user-controlled current directory.
    filename = "gba_double_repair.dll" if sys.platform == "win32" else "gba_double_repair.so"
    directory = (Path(sys._MEIPASS) if getattr(sys, "frozen", False)
                 and hasattr(sys, "_MEIPASS") else Path(__file__).resolve().parent)
    with _LOAD_LOCK:
        return Solver(directory / filename)


def _search(solver, short, seed, target16, target32):
    started = time.perf_counter_ns()
    try:
        status, value = solver.candidates(short, seed, target16, target32)
        # Independent verification at the live acceptance boundary, even
        # if a different Solver implementation is injected by a test.
        if status == 1:
            if (not isinstance(value, bytes) or len(value) != 512
                    or binascii.crc_hqx(value, seed) != target16
                    or binascii.crc32(value) != target32):
                raise ValueError("Invalid native candidate")
        elif status not in (0, 2):
            raise ValueError("Invalid native status")
    except Exception:
        status, value = -1, None
    return status, value, (time.perf_counter_ns() - started) // 1000


class NativeRepair:
    """One bounded executor per dump; no worker writes serial or ROM data."""

    def __init__(self, solver):
        self.solver = solver
        self.executor = ThreadPoolExecutor(max_workers=1, thread_name_prefix="gba-repair")
        self.pending = []
        self.stats = dict.fromkeys((
            "eligible", "submitted", "staged", "completed", "recovered",
            "overlap_recovered", "post_recovered", "no_match", "ambiguous",
            "errors", "busy", "late", "discarded", "native_us", "wait_us",
            "span_offered", "span_submitted", "span_completed", "span_recovered",
            "span_blocks", "span_overlap_blocks", "span_no_match", "span_ambiguous",
            "span_budget", "span_errors", "span_late", "span_discarded",
            "span_native_calls", "span_us", "span_wait_us",
        ), 0)
        self.round = None
        # Warm the worker before any UART payload is received.
        try:
            self.executor.submit(lambda: None).result(timeout=0.05)
        except Exception:
            self.executor.shutdown(wait=False, cancel_futures=True)
            raise

    def new_round(self):
        if self.round is not None:
            self.round.close()
        self.round = NativeRound(self)
        return self.round

    def submit(self, short, seed, target16, target32):
        f = self._enqueue(_search, short, seed, target16, target32)
        if f is not None:
            self.stats["submitted"] += 1
        return f

    def submit_span(self, raw, indexes, round_number):
        f = self._enqueue(solve_span, raw, indexes, round_number)
        if f is not None:
            self.stats["span_submitted"] += 1
        return f

    def _enqueue(self, fn, *args):
        self.pending = [f for f in self.pending if not f.done()]
        if len(self.pending) >= MAX_PENDING:
            self.stats["busy"] += 1
            return None
        try:
            f = self.executor.submit(fn, self.solver, *args)
        except Exception:
            self.stats["errors"] += 1
            return None
        self.pending.append(f)
        return f

    def close(self):
        if self.round is not None:
            self.round.close()
            self.round = None
        # A running C call cannot be interrupted. It has a fixed search
        # size, no mutable transfer state, and no serial/file access.
        self.executor.shutdown(wait=False, cancel_futures=True)


class NativeRound:
    def __init__(self, owner):
        self.owner = owner
        self.jobs = {}
        self.span_jobs = {}
        self.span_tried = set()
        self.deadline = None

    def begin_recovery(self):
        self.deadline = time.perf_counter_ns() + POST_ROUND_BUDGET_NS

    def offer(self, key, index, frame, header, seed, matches, *, staged):
        # Do not alter the legacy candidate set or try other partitions.
        # Search only the exact case measured by the offline experiment.
        if matches or len(header) != 4 or len(frame) != 520 or not frame.startswith(header):
            return
        stats = self.owner.stats
        stats["eligible"] += 1
        if self.deadline is not None and time.perf_counter_ns() >= self.deadline:
            stats["late"] += 1
            return
        job_key = (key, index)
        if job_key in self.jobs:
            return
        f = self.owner.submit(bytes(frame[4:-6]), seed,
                              int.from_bytes(frame[-6:-4], "little"),
                              int.from_bytes(frame[-4:], "little"))
        if f is not None:
            self.jobs[job_key] = (f, staged)
            if staged:
                stats["staged"] += 1

    def resolve(self, key, index, matches):
        if matches:
            return matches
        job = self.jobs.pop((key, index), None)
        if job is None:
            return matches
        future, staged = job
        stats = self.owner.stats
        if not future.done():
            remaining = max(0, (self.deadline - time.perf_counter_ns()) / 1e9)
            if not remaining:
                future.cancel()
                stats["late"] += 1
                return matches
            started = time.perf_counter_ns()
            try:
                result = future.result(timeout=remaining)
            except TimeoutError:
                future.cancel()
                stats["late"] += 1
                return matches
            except Exception:
                stats["errors"] += 1
                return matches
            finally:
                stats["wait_us"] += (time.perf_counter_ns() - started) // 1000
        else:
            try:
                result = future.result()
            except Exception:
                stats["errors"] += 1
                return matches
        status, value, us = result
        stats["completed"] += 1
        stats["native_us"] += us
        if status == 1:
            stats["recovered"] += 1
            stats["overlap_recovered" if staged else "post_recovered"] += 1
            return {value}
        stats[{0: "no_match", 2: "ambiguous", -1: "errors"}[status]] += 1
        return matches

    def offer_span(self, key, raw, indexes, round_number, *, staged):
        n = len(indexes)
        if not (2 <= n <= MAX_FRAMES and n*(FRAME-2) <= len(raw) <= n*FRAME-2):
            return
        if key in self.span_tried:
            return
        self.span_tried.add(key)
        stats = self.owner.stats
        stats["span_offered"] += 1
        if self.deadline is not None and time.perf_counter_ns() >= self.deadline:
            stats["span_late"] += 1
            return
        future = self.owner.submit_span(bytes(raw), tuple(indexes), round_number)
        if future is not None:
            self.span_jobs[key] = (future, staged)

    def resolve_span(self, key, blocks):
        job = self.span_jobs.pop(key, None)
        if job is None:
            return [], False
        future, staged = job
        stats = self.owner.stats
        started = time.perf_counter_ns()
        waited = not future.done()
        try:
            if waited:
                remaining = max(0, (self.deadline - started) / 1e9)
                if not remaining:
                    future.cancel()
                    stats["span_late"] += 1
                    return [], False
                result = future.result(timeout=remaining)
            else:
                result = future.result()
        except TimeoutError:
            future.cancel()
            stats["span_late"] += 1
            return [], False
        except Exception:
            stats["span_errors"] += 1
            return [], False
        finally:
            if waited:
                us = (time.perf_counter_ns() - started) // 1000
                stats["span_wait_us"] += us
                stats["wait_us"] += us
        status, values, calls, us = result
        stats["span_completed"] += 1
        stats["span_native_calls"] += calls
        stats["span_us"] += us
        if status != 1:
            stats[{0: "span_no_match", 2: "span_ambiguous", 3: "span_budget",
                   -1: "span_errors"}[status]] += 1
            return [], False
        # The worker has verified both CRCs and the entire partition.
        # Never overwrite blocks already accepted by the original receiver;
        # if such a block disagrees, reject the whole proposed span.
        if any(index in blocks and blocks[index] != value for index, _, value in values):
            stats["span_errors"] += 1
            return [], False
        candidates = [(index, size, {value}) for index, size, value in values
                      if index not in blocks]
        if candidates:
            stats["span_recovered"] += 1
            stats["span_blocks"] += len(candidates)
            if staged:
                stats["span_overlap_blocks"] += len(candidates)
        return candidates, staged

    def close(self):
        for future, _ in self.span_jobs.values():
            future.cancel()
            self.owner.stats["span_discarded"] += 1
        self.span_jobs.clear()
        self.span_tried.clear()
        for future, _ in self.jobs.values():
            future.cancel()
            self.owner.stats["discarded"] += 1
        self.jobs.clear()
