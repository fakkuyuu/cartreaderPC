"""Opt-in, bounded, local-only capture of the bytes that cause GBA retries.

Never changes blocks or the retry mask. Save after successful transfer.
Unlike rxtrace.json, this diagnostic contains small pieces of ROM data.
"""
import base64
import json
from pathlib import Path

MAX_BYTES = 16 * 1024 * 1024
MAX_RECORDS = 16384


class RepairCapture:
    def __init__(self, length, window):
        self.length = length
        self.window = window
        self.records = []
        self.pending = []
        self.bytes = 0
        self.retry_requests = 0
        self.uncaptured = 0
        self.failed = False

    def round(self, first, count, frames, missing_mask, ended):
        missing = missing_mask.bit_count()
        self.retry_requests += missing
        if not missing:
            return
        if self.failed or frames is None or frames.raw is None:
            self.uncaptured += missing
            return
        captured_mask = 0
        left_rank, left_at = -1, -frames.FRAME

        def add(right_rank, right_at, boundary):
            nonlocal captured_mask
            positions = frames.positions[left_rank+1:right_rank]
            indexes = [first + i for i in positions if missing_mask & (1 << i)]
            if not indexes:
                return
            start = left_at + frames.FRAME
            if not 0 <= start <= right_at <= len(frames.raw):
                return
            size = right_at - start + len(positions) * frames.block_size
            if self.bytes + size > MAX_BYTES or len(self.records) >= MAX_RECORDS:
                return
            raw = bytes(frames.raw[start:right_at])
            record = {
                "first": first, "count": count, "round": frames.round_number,
                "positions": [first + i for i in positions],
                "missing": indexes, "start": start, "end": right_at,
                "left_assumed": left_rank < 0, "right_boundary": boundary,
                "ended": bool(ended),
                "staged": (first, left_rank, right_rank, left_at, right_at) in frames._staged,
                "raw": raw,
            }
            self.records.append(record)
            self.pending.append(record)
            self.bytes += size
            for index in indexes:
                captured_mask |= 1 << (index - first)

        for right_rank, relative in enumerate(frames.positions):
            if relative == count:
                if ended and frames.anchors[count] >= 0:
                    add(right_rank, frames.anchors[count], "end")
                else:
                    add(right_rank, len(frames.raw), "unconfirmed")
                break
            at = frames.anchors[relative]
            if at < 0:
                continue
            add(right_rank, at, "data")
            left_rank, left_at = right_rank, at
        self.uncaptured += (missing_mask & ~captured_mask).bit_count()

    def finish_window(self, first, blocks):
        # Reference bytes are the final dual-CRC validated result of the
        # original receiver, NOT an oracle for the candidate search.
        for record in self.pending:
            if record["first"] != first:
                raise ValueError("Capture window mismatch")
            record["reference"] = [blocks[i] for i in record["positions"]]
        self.pending.clear()

    def write(self, path, log):
        if self.failed or self.pending:
            log("[GBA 2M repair capture] incomplete; not saved\n")
            return
        def b64(data):
            return base64.b64encode(data).decode("ascii")
        records = [dict(r, raw=b64(r["raw"]),
                        reference=[b64(b) for b in r["reference"]])
                   for r in self.records]
        report = {"version": 1, "mode": 39, "length": self.length,
                  "frame_size": 512, "frame_overhead": 10,
                  "window_blocks": self.window, "retry_requests": self.retry_requests,
                  "uncaptured": self.uncaptured, "records": records,
                  "notes": "Local ROM fragments. Do not upload or commit. Reference is final validated payload."}
        path = Path(path)
        with path.open("w", encoding="utf-8") as f:
            json.dump(report, f, separators=(",", ":"))
        log(f"[GBA 2M repair capture] retries={self.retry_requests} "
            f"captured={self.retry_requests-self.uncaptured} "
            f"spans={len(records)} uncaptured={self.uncaptured} bytes={self.bytes}\n")
        log(f"[GBA 2M repair capture] Saved {path}\n")
