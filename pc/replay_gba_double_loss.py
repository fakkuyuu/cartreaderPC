"""Offline mode-39 capture replay. Never use the reference as a repair oracle."""
import argparse
import base64
import binascii
from collections import Counter
import ctypes
import json
from pathlib import Path
import random
import statistics
import struct
import time

import gba_crc_repair as legacy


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


def self_test(solver):
    rng = random.Random(39)
    cases = [(rng.randbytes(512), rng.randrange(65536),
              *sorted(rng.sample(range(512), 2))) for _ in range(1000)]
    for data in (bytes(512), bytes([255])*512, bytes(range(256))*2,
                 b"AB"*256, b"\0\0\0\1"*128):
        for i, j in ((0, 1), (0, 511), (255, 256), (510, 511), (1, 300)):
            cases.append((data, 65535, i, j))
    times = []
    ambiguous = 0
    for data, seed, i, j in cases:
        short = data[:i] + data[i+1:j] + data[j+1:]
        started = time.perf_counter_ns()
        status, value = solver.candidates(short, seed, binascii.crc_hqx(data, seed),
                                          binascii.crc32(data))
        times.append((time.perf_counter_ns() - started) / 1000)
        if status == 2:
            ambiguous += 1
        elif status != 1 or value != data:
            raise AssertionError(f"Two-deletion mismatch at {i},{j}: {status}")
    for _ in range(20):
        short = rng.randbytes(510)
        solver.candidates(short, 65535, rng.randrange(65536), rng.randrange(2**32))
    return {"cases": len(cases), "unique_correct": len(cases)-ambiguous,
            "ambiguous": ambiguous, "median_us": statistics.median(times),
            "max_us": max(times), "initialization_us": solver.init_us}


def replay(path, solver):
    report = json.loads(Path(path).read_text(encoding="utf-8"))
    if (report.get("version"), report.get("mode"), report.get("frame_size"),
            report.get("frame_overhead")) != (1, 39, 512, 10):
        raise ValueError("Unsupported capture format")
    counts = Counter()
    times = []
    staged_us = post_us = 0
    rescued = set()
    b64 = lambda s: base64.b64decode(s, validate=True)
    for record in report["records"]:
        positions = record["positions"]
        pending = set(record["missing"])
        counts["captured_requests"] += len(pending)
        raw = b64(record["raw"])
        references = dict(zip(positions, map(b64, record["reference"])))
        # Reconstruct precisely the same structural partition search used
        # by mode 39, without access to the reference bytes.
        if (record["right_boundary"] == "unconfirmed" or
                (record["left_assumed"] and not record["ended"])):
            counts["unconfirmed_boundary"] += len(pending)
            continue
        first = record["first"]
        relative = [i-first for i in positions]
        cap = legacy.InlineFrames(record["count"], 512,
                                  round_number=record["round"],
                                  requested_mask=sum(1 << i for i in relative),
                                  magic=b"GB")
        cap.raw = bytearray(raw)
        span = cap._inline_span(first, 0, len(raw), relative)
        if span is None and len(positions)*cap.FRAME-len(raw) >= 2:
            span = cap._inline_span(first, 0, len(raw), relative, max_loss=2)
            if span is None and len(relative) > 1 and not record["staged"]:
                span = cap._inline_span(first, 0, len(raw), relative, max_loss=2, verify=True)
        if span is None:
            counts["unpartitioned"] += len(pending)
            continue
        for index, frame, header, seed in span:
            if index not in pending:
                continue
            if len(frame) != cap.FRAME-2 or not frame.startswith(header):
                counts["not_two_payload_deletions"] += 1
                continue
            # Existing candidate search must not already solve it. Keep
            # ambiguity with header/adjacent repairs a conservative fallback.
            old = cap._variants(frame, header, seed, 512)
            if old:
                counts["legacy_candidate_present"] += 1
                continue
            counts["native_attempted"] += 1
            started = time.perf_counter_ns()
            status, candidate = solver.candidates(bytes(frame[len(header):-6]), seed,
                int.from_bytes(frame[-6:-4], "little"), int.from_bytes(frame[-4:], "little"))
            us = (time.perf_counter_ns() - started)/1000
            times.append(us)
            if record["staged"]:
                staged_us += us
            else:
                post_us += us
            if status == 0:
                counts["no_match"] += 1
            elif status == 2:
                counts["ambiguous"] += 1
            elif candidate != references[index]:
                counts["unique_wrong_reference"] += 1
            else:
                counts["newly_recovered_events"] += 1
                rescued.add(index)
    if counts["captured_requests"] + report["uncaptured"] != report["retry_requests"]:
        raise ValueError("Retry capture accounting mismatch")
    # Multiple retry events can refer to the same block. Count each index
    # only once for a conservative wire-time estimate.
    wire_ms = len(rescued)*522/200
    return {"file": Path(path).name, "retry_requests": report["retry_requests"],
            "uncaptured": report["uncaptured"], **dict(counts),
            "newly_recovered_unique_blocks": len(rescued),
            "native_median_us": statistics.median(times) if times else None,
            "native_max_us": max(times) if times else None,
            "native_total_us": round(sum(times)), "potential_overlap_us": round(staged_us),
            "post_round_us": round(post_us), "wire_saving_ms": wire_ms,
            "wire_minus_post_ms": round(wire_ms-post_us/1000, 3),
            "wire_minus_all_native_ms": round(wire_ms-(post_us+staged_us)/1000, 3),
            "warning": "Offline estimate only; no claim that all overlap is free. "
                       "Unpartitioned/uncaptured frames are not searched; reference comparison "
                       "is performed only after unique dual-CRC candidate selection."}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--library", required=True)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("captures", nargs="*")
    args = parser.parse_args()
    solver = Solver(args.library)
    if args.self_test:
        print(json.dumps({"self_test": self_test(solver)}, indent=2))
    if not args.self_test and not args.captures:
        parser.error("Provide --self-test or a capture file")
    wrong = 0
    for path in args.captures:
        result = replay(path, solver)
        print(json.dumps(result, indent=2))
        wrong += result.get("unique_wrong_reference", 0)
    if wrong:
        raise SystemExit("Unsafe: unique candidate differs from validated reference")


if __name__ == "__main__":
    main()
