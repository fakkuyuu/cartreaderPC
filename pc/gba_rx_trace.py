"""Experimental GBA receive trace. No ROM payload is retained here."""
from array import array
import base64
from bisect import bisect_right
from collections import Counter
import json
import sys
import time
import zlib


def new_round(first, count, number, requested_mask, epoch_ns):
    return {
        "first_block": first, "block_count": count, "round": number,
        "requested_mask": hex(requested_mask),
        "start_us": (time.perf_counter_ns() - epoch_ns) // 1000,
        "epoch_ns": epoch_ns, "chunk_ends": array("I"),
        # Only initial rounds send every block in consecutive order.
        "anchors": array("i", [-1]) * (count + 1) if number == 0 else None,
        "rejects": [],
    }


def note_reject(record, kind, index, start, read_end, header_round, end_flag):
    # A rejected candidate's header is NOT guaranteed to be authentic.
    record["rejects"].append({
        "kind": kind, "index": index, "observed_start": start,
        "decision_read_end": read_end, "header_round": header_round,
        "end_flag": end_flag,
        "time_us": (time.perf_counter_ns() - record["epoch_ns"]) // 1000,
    })


def finish_round(record, missing_mask, received, ended):
    record.update(missing_mask=hex(missing_mask), received_bytes=received,
                  ended=bool(ended),
                  finish_us=(time.perf_counter_ns() - record["epoch_ns"]) // 1000)


def pack_ends(ends):
    # Explicit little-endian 32-bit offsets, independent of host byte order.
    if ends.itemsize != 4:
        raise ValueError("RX trace needs 32-bit array elements")
    if sys.byteorder != "little":
        ends = array("I", ends)
        ends.byteswap()
    return base64.b64encode(zlib.compress(ends.tobytes(), 1)).decode("ascii")


def span_boundaries(ends, start, finish):
    # These are read() boundaries, NOT physical USB packet boundaries.
    # Include the next chunk ending after start and count of ends in the span.
    left = bisect_right(ends, start)
    right = bisect_right(ends, finish)
    return {
        "chunk_start": ends[left - 1] if left else 0,
        "chunk_end": ends[left] if left < len(ends) else None,
        "read_ends_in_span": max(0, right - left),
    }


def write_trace(path, rounds, length, block_size, window, elapsed, log, *, overhead=12):
    missing_blocks = []
    chunk_sizes = Counter()
    deficit_spans = 0
    deficit_bytes = 0
    for record in rounds:
        ends = record.pop("chunk_ends")
        anchors = record.pop("anchors")
        record.pop("epoch_ns")
        previous_end = 0
        for end in ends:
            chunk_sizes[end - previous_end] += 1
            previous_end = end
        record["chunk_ends_u32le_zlib_b64"] = pack_ends(ends)
        for event in record["rejects"]:
            event.update(span_boundaries(ends, event["observed_start"],
                                         event["decision_read_end"]))
        if anchors is None:
            continue
        first = record["first_block"]
        count = record["block_count"]
        mask = int(record["missing_mask"], 16)
        missing_blocks.extend(first + i for i in range(count) if mask & (1 << i))
        record["anchor_spans"] = []
        previous_index, previous_pos, assumed = 0, 0, True
        for index, pos in enumerate(anchors):
            if pos < 0:
                continue
            if index == 0:
                previous_index, previous_pos, assumed = index, pos, False
                continue
            # Between two validated header starts, the expected distance
            # is (block delta)*(payload+overhead). For the first span without a
            # validated starting header, the origin is only an assumption.
            observed = pos - previous_pos
            expected = (index - previous_index) * (block_size + overhead)
            delta = expected - observed
            if delta:
                span = {
                    "first_block": first + previous_index,
                    "next_block": first + index,
                    "observed_start": previous_pos, "observed_end": pos,
                    "deficit_bytes": delta, "origin_assumed": assumed,
                    "end_is_marker": index == count,
                }
                span.update(span_boundaries(ends, previous_pos, pos))
                record["anchor_spans"].append(span)
                if delta > 0 and not assumed:
                    deficit_spans += 1
                    deficit_bytes += delta
            previous_index, previous_pos, assumed = index, pos, False
        # An unconfirmed tail cannot provide a reliable right-hand anchor.
    # Merge adjacent missing blocks into clusters, even across window boundaries.
    clusters = [i for n, i in enumerate(missing_blocks)
                if n == 0 or i != missing_blocks[n - 1] + 1]
    gaps = Counter(b - a for a, b in zip(clusters, clusters[1:]))
    summary = {
        "initial_missing_blocks": len(missing_blocks),
        "initial_missing_clusters": len(clusters),
        "top_cluster_gaps_blocks": gaps.most_common(12),
        "anchor_deficit_spans": deficit_spans,
        "anchor_deficit_bytes": deficit_bytes,
        "top_read_chunk_sizes": chunk_sizes.most_common(12),
    }
    report = {
        "version": 1, "length": length, "frame_size": block_size,
        "window_blocks": window, "elapsed_seconds": elapsed, "frame_overhead": overhead,
        "notes": [
            "No ROM data; only masks, positions, counts and diagnostic times.",
            "Observed offsets and chunk ends are round-local. Times are host observation times.",
            "Chunk ends are serial read boundaries, not USB packet boundaries.",
            "Candidate header indexes may be false. Anchor spans infer net deficits, not exact lost bytes.",
            "Summary excludes spans with an assumed starting origin.",
            "A gap between initial missing clusters is in block numbers, not physical time.",
        ],
        "summary": summary, "rounds": rounds,
    }
    with path.open("w", encoding="utf-8") as target:
        json.dump(report, target, separators=(",", ":"))
    log("[GBA 2M RX trace] initial_missing={} clusters={} gap_blocks_top={} "
        "anchor_deficit_spans={} anchor_deficit_bytes={} read_sizes_top={}\n".format(
            len(missing_blocks), len(clusters), gaps.most_common(8),
            deficit_spans, deficit_bytes, chunk_sizes.most_common(8)))
    log(f"[GBA 2M RX trace] Saved {path}\n")
