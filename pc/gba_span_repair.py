"""Bounded CRC-verified partition search for otherwise unresolved mode-39 spans.

Every accepted frame must retain both original complete CRC trailers. Never
infer a missing checksum, use reference ROM data, or accept a partial path.
"""
import binascii
import struct
import time

MAX_FRAMES = 4
MAX_EDGES = 24
MAX_NATIVE = 8
FRAME = 522


def solve_span(solver, raw, indexes, round_number):
    """Return (status, immutable candidates, native_calls, elapsed_us).

    Status 0=no path, 1=unique complete path, 2=ambiguous, 3=budget,
    -1=solver error. Reject the whole span on an ambiguous edge or an
    exhausted search, even if another candidate path looked promising.
    """
    from gba_crc_repair import InlineFrames
    from gba_native_repair import _search

    started = time.perf_counter_ns()
    calls = 0
    paths = []
    checks = {}
    failure = 0
    n = len(indexes)

    def result(status, candidates=()):
        return status, candidates, calls, (time.perf_counter_ns()-started)//1000

    if not (2 <= n <= MAX_FRAMES and n*(FRAME-2) <= len(raw) <= n*FRAME-2
            and 0 <= round_number <= 9 and tuple(sorted(set(indexes))) == indexes):
        return result(0)
    headers = [b"GB"+struct.pack("<H", (i & 1023) | (round_number << 10)) for i in indexes]
    seeds = [binascii.crc_hqx(struct.pack("<IBB", i, round_number, 0), 0xffff) for i in indexes]

    def walk(at, k, path):
        nonlocal calls, failure
        if failure or len(paths) > 1:
            return
        if k == n:
            if at == len(raw):
                paths.append(path)
            return
        header, seed = headers[k], seeds[k]
        remaining = n-k-1
        for lost in range(3):
            after = at+FRAME-lost
            if not remaining*(FRAME-2) <= len(raw)-after <= remaining*FRAME:
                continue
            frame = raw[at:after]
            intact = frame.startswith(header)
            if not (intact or (lost >= 1 and InlineFrames._header_short(frame, header, 1))
                    or (lost == 2 and InlineFrames._header_short(frame, header, 2))):
                continue
            key = (k, at, after)
            if key not in checks:
                if len(checks) >= MAX_EDGES:
                    failure = 3
                    return
                matches = InlineFrames._variants(frame, header, seed, 512)
                if len(matches) > 1:
                    failure = 2
                    return
                # Include separated deletions even if the original candidate
                # search already found an adjacent/header repair. Uniqueness
                # must cover all supported hypotheses for this new path.
                if intact and lost == 2:
                    if calls >= MAX_NATIVE:
                        failure = 3
                        return
                    calls += 1
                    status, value, _ = _search(solver, frame[4:-6], seed,
                        int.from_bytes(frame[-6:-4], "little"),
                        int.from_bytes(frame[-4:], "little"))
                    if status == -1:
                        failure = -1
                        return
                    if status == 2:
                        failure = 2
                        return
                    if status == 1:
                        matches.add(value)
                    if len(matches) > 1:
                        failure = 2
                        return
                checks[key] = next(iter(matches)) if matches else None
            value = checks[key]
            if value is not None:
                walk(after, k+1, path+((indexes[k], len(frame), value),))
                if failure or len(paths) > 1:
                    return
    walk(0, 0, ())
    if failure:
        return result(failure)
    if len(paths) > 1:
        return result(2)
    return result(1, paths[0]) if paths else result(0)
