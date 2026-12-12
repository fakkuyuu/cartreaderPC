"""Experimental GBA stream with CRC16 and selective retransmission."""
import binascii
import struct
import time

import gba_crc_repair as repair
from gba_rx_trace import new_round, note_reject, finish_round, write_trace

from protocol import ProtocolError

MAGIC = b"GB2M"
SHORT_MAGIC = b"GB"
HEADER = struct.Struct("<IBB")
MAX_ROUNDS = 10
DEFAULT_IDLE_MS = 450
GBA_DATA_IDLE_MS = 100
GBA_WIDE_WINDOW_MODE = 16
GBA_64BLOCK_WINDOW_MODE = 17
GBA_128BLOCK_WINDOW_MODE = 18
GBA_256BLOCK_WINDOW_MODE = 19
GBA_512BLOCK_WINDOW_MODE = 20
GBA_256B_WIDE_WINDOW_MODE = 21
GBA_256B_512BLOCK_WINDOW_MODE = 24
GBA_128B_WIDE_WINDOW_MODE = 25
GBA_128B_1024BLOCK_WINDOW_MODE = 29
GBA_256B_1024BLOCK_WINDOW_MODE = 30
GBA_COMPACT_MODE = 31
GBA_LEGACY_REPAIR_MODE = 32
GBA_REPAIR_MODE = 33
GBA_INLINE_CRC32_MODE = 34
GBA_INLINE_CRC32_512_MODE = 35
# Mode 36 is reserved for the rejected 1024-byte frame experiment.
GBA_INLINE_CRC32_512_LARGE_MODE = 37
GBA_INLINE_CRC32_512_FAST_MODE = 38
GBA_INLINE_CRC32_512_SHORT_MODE = 39
# Opt-in common 64 KiB modes retain the legacy 12-byte CRC16 frame.
COMMON_FAST_MODES = {40: "SNES", 41: "SNES", 42: "MD", 43: "N64"}
COMMON_REPAIR_MODES = {44: "SNES", 45: "SNES", 46: "MD", 47: "N64"}
COMMON_WIDE_MODES = {48: "SNES", 49: "SNES", 51: "N64"}
COMMON_DIRECT_MD_MODE = 50
COMMON_ADVANCED_MODES = {**COMMON_WIDE_MODES, COMMON_DIRECT_MD_MODE: "MD"}
COMMON_SHORT_MODES = {**COMMON_REPAIR_MODES, **COMMON_ADVANCED_MODES}
GBA_FAST_FINISH_MAGIC = b"GB2F"
COMPACT_HEADER = struct.Struct("<H")
N64_HANDOFF_MAGIC = b"N64D"
N64_HANDOFF_ACK = b"N64A"


def retry_window_bytes(mode, block_size, configured_window=65536):
    """Negotiate explicit wider modes, never expand legacy modes."""
    if mode in COMMON_WIDE_MODES:
        if block_size != 512:
            return 0
        requested = 524288
    elif mode in COMMON_FAST_MODES or mode in COMMON_SHORT_MODES:
        if block_size != 512:
            return 0
        requested = 65536
    elif mode in (GBA_256B_1024BLOCK_WINDOW_MODE, GBA_COMPACT_MODE, GBA_LEGACY_REPAIR_MODE, GBA_REPAIR_MODE, GBA_INLINE_CRC32_MODE):
        if block_size != 256:
            return 0
        requested = 262144
    elif mode in (GBA_INLINE_CRC32_512_MODE, GBA_INLINE_CRC32_512_LARGE_MODE, GBA_INLINE_CRC32_512_FAST_MODE, GBA_INLINE_CRC32_512_SHORT_MODE):
        if block_size != 512:
            return 0
        requested = 262144 if mode == GBA_INLINE_CRC32_512_MODE else 524288
    elif mode == 36:
        return 0
    elif GBA_WIDE_WINDOW_MODE <= mode <= GBA_512BLOCK_WINDOW_MODE:
        if block_size != 512:
            return 0
        requested = 16384 << (mode - GBA_WIDE_WINDOW_MODE)
    elif GBA_256B_WIDE_WINDOW_MODE <= mode <= GBA_256B_512BLOCK_WINDOW_MODE:
        if block_size != 256:
            return 0
        requested = 16384 << (mode - GBA_256B_WIDE_WINDOW_MODE)
    elif GBA_128B_WIDE_WINDOW_MODE <= mode <= GBA_128B_1024BLOCK_WINDOW_MODE:
        if block_size != 128:
            return 0
        requested = 8192 << (mode - GBA_128B_WIDE_WINDOW_MODE)
    else:
        # An old firmware must not receive an unsupported 128-byte frame shift.
        return 0 if block_size == 128 else 8192
    return requested if type(configured_window) is int and configured_window in (8192, 16384, 32768, 65536, 131072, 262144, 524288) and requested <= configured_window else 0


def unpack_compact(buffer, offset, first):
    packed, = COMPACT_HEADER.unpack_from(buffer, offset)
    # Values 2 and 3 for end are invalid (reserved bit set).
    # The header contains the low TEN bits of the absolute block number.
    # Mode 35 windows start on multiples of 512, not always 1024.
    # Reconstruct using the enclosing 1024-block address range and let
    # receive_window enforce the actual window's range and requested mask.
    return (first & ~1023) + (packed & 1023), (packed >> 10) & 15, packed >> 14


def retry_reply(round_number, mask, mask_bytes):
    body = bytes((0xA7, round_number)) + mask.to_bytes(mask_bytes, "little")
    return body + struct.pack("<H", binascii.crc_hqx(body, 0xffff))


def complete_n64_handoff(wire, stop, cancel):
    """Confirm the reader consumed the final zero-mask before leaving 2 Mbps."""
    deadline = time.monotonic() + 2.5
    marker = bytearray()
    while len(marker) < 6 and time.monotonic() < deadline:
        if stop.is_set() or (cancel is not None and cancel.is_set()):
            raise ProtocolError("N64 2M handoff cancelled")
        chunk = wire.read(6 - len(marker))
        if chunk:
            marker.extend(chunk)
    if len(marker) != 6:
        raise ProtocolError("reader did not send the final N64 2M handoff marker")
    observed = marker.hex(" ")
    if marker[:4] != N64_HANDOFF_MAGIC:
        raise ProtocolError(f"invalid final N64 2M handoff marker: bytes={observed}")
    expected = binascii.crc_hqx(marker[:4], 0xffff)
    if int.from_bytes(marker[4:], "little") != expected:
        raise ProtocolError(f"final N64 2M handoff marker CRC mismatch: bytes={observed}")
    acknowledgement = N64_HANDOFF_ACK + struct.pack(
        "<H", binascii.crc_hqx(N64_HANDOFF_ACK, 0xffff))
    if wire.write(acknowledgement) != len(acknowledgement):
        raise ProtocolError("final N64 2M handoff acknowledgement was not sent")
    wire.flush()


def complete_gba_fast_finish(wire, stop, cancel):
    """A CRC-checked final marker proves the AVR consumed the last ACK.

    A missing or corrupted marker does not invalidate the checked ROM.
    Fall back to the established 40 ms guard, not an early baud switch.
    Firmware keeps its original 150 + 100 ms return-to-safe-baud guards.
    """
    deadline = time.monotonic() + 0.04
    marker = bytearray()
    while len(marker) < 6 and time.monotonic() < deadline:
        if stop.is_set() or (cancel is not None and cancel.is_set()):
            raise ProtocolError("GBA 2M final confirmation cancelled")
        chunk = wire.read(6 - len(marker))
        if chunk:
            marker.extend(chunk)
    if (len(marker) == 6 and marker[:4] == GBA_FAST_FINISH_MAGIC
            and binascii.crc_hqx(marker[:4], 0xffff) == int.from_bytes(marker[4:], "little")):
        return True
    # A full but bad marker may arrive immediately; it cannot shorten
    # the legacy guard. Drain only the expected six bytes at 2 Mbps.
    remaining = deadline - time.monotonic()
    if remaining > 0:
        time.sleep(remaining)
    return False


# Diagnostic counters are candidate rejection events, not unique lost
# frames or physical UART error counts. Keep them off the ready/handoff path.
RX_PROFILE_KEYS = (
    "header_reject", "data_crc_reject", "end_crc_reject", 
    "boundary_magic_reject", "boundary_header_reject", "boundary_end_crc_reject", 
    "timeout_tail_bytes", "read_chunks", "max_read_bytes", 
    "expected_wire_bytes", "received_wire_bytes", "ended_deficit_bytes", 
    "timeout_deficit_bytes", "surplus_bytes", "ended_deficit_rounds", 
    "timeout_deficit_rounds", "round0_sent", "round0_missing", 
    "retry_sent", "retry_missing",
)


def record_rx_round(profile, requested, missing, block_size, received, ended, round_number, overhead=12, end_overhead=None):
    # Every round sends requested data frames and an end marker.
    # A deficit is bytes not observed in this round, not proof of where they
    # disappeared. A surplus may include delayed/duplicate bytes.
    expected = requested * (block_size + overhead) + (overhead if end_overhead is None else end_overhead)
    profile["expected_wire_bytes"] += expected
    profile["received_wire_bytes"] += received
    if received < expected:
        kind = "ended" if ended else "timeout"
        profile[kind + "_deficit_bytes"] += expected - received
        profile[kind + "_deficit_rounds"] += 1
    elif received > expected:
        profile["surplus_bytes"] += received - expected
    kind = "round0" if round_number == 0 else "retry"
    profile[kind + "_sent"] += requested
    profile[kind + "_missing"] += missing


def receive_window(wire, first, count, round_number, blocks, stop, cancel, block_size, label="GBA", *, data_idle_ms=DEFAULT_IDLE_MS, rx_profile=None, trace_round=None, compact=False, requested_mask=0, short_frames=None, reader_errors=None, inline_crc=False, short_header=False, read_chunk=None):
    if read_chunk is not None and not short_header:
        raise ValueError("Native read source requires mode 39")
    if short_header and not (inline_crc and compact):
        raise ValueError("Short GBA header requires inline CRC32")
    if inline_crc and not compact:
        raise ValueError("Inline CRC32 requires compact frames")
    magic = SHORT_MAGIC if short_header else MAGIC
    magic_size = len(magic)
    overhead = 6 if short_header else 8 if compact else 12
    header_end = overhead - 2
    buffer = bytearray()
    received = 0
    chunk_ends = trace_round["chunk_ends"] if trace_round is not None else None
    anchors = trace_round["anchors"] if trace_round is not None else None
    if short_frames is not None:
        if anchors is not None:
            short_frames.anchors = anchors
        else:
            anchors = short_frames.anchors
    deadline = time.monotonic() + DEFAULT_IDLE_MS / 1000
    while time.monotonic() < deadline:
        if stop.is_set() or (cancel is not None and cancel.is_set()):
            raise ProtocolError(f"{label} 2M transfer cancelled")
        chunk = wire.read(wire.in_waiting or 1) if read_chunk is None else read_chunk()
        if not chunk:
            continue
        received += len(chunk)
        if chunk_ends is not None:
            chunk_ends.append(received)
        if rx_profile is not None:
            rx_profile["read_chunks"] += 1
            if len(chunk) > rx_profile["max_read_bytes"]:
                rx_profile["max_read_bytes"] = len(chunk)
        buffer.extend(chunk)
        if short_frames is not None:
            short_frames.append(chunk)
        deadline = time.monotonic() + data_idle_ms / 1000
        while True:
            start = buffer.find(magic)
            if start < 0:
                del buffer[:-(magic_size - 1)]
                break
            if start:
                del buffer[:start]
            if len(buffer) < overhead:
                break
            index, frame_round, end = (unpack_compact(buffer, magic_size, first) if compact
                                       else HEADER.unpack_from(buffer, 4))
            if (frame_round != round_number or end not in (0, 1)
                    or not first <= index < first + count or (end and index != first)
                    or (compact and not end and not (requested_mask & (1 << (index - first))))):
                if reader_errors is not None and buffer.startswith(repair.FAULT_MAGIC):
                    if len(buffer) < repair.FAULT_SIZE:
                        break
                    fault = repair.reader_fault(buffer)
                    if fault and not reader_errors:
                        reader_errors.append(fault)
                if rx_profile is not None:
                    rx_profile["header_reject"] += 1
                if trace_round is not None:
                    note_reject(trace_round, "header", index, received - len(buffer), received, frame_round, end)
                del buffer[0]
                continue
            length = overhead if end else overhead + block_size + (4 if inline_crc else 0)
            if len(buffer) < length:
                break
            # Reconstruct the original absolute header before checking CRC.
            # This binds even compressed frames to their window and round.
            crc_end = length - 4 if inline_crc and not end else length
            body = (HEADER.pack(index, frame_round, end) + buffer[header_end:crc_end - 2]
                    if compact else buffer[4:crc_end - 2])
            checksum = int.from_bytes(buffer[crc_end - 2:crc_end], "little")
            if (binascii.crc_hqx(body, 0xffff) != checksum
                    or (inline_crc and not end and binascii.crc32(body[HEADER.size:])
                        != int.from_bytes(buffer[crc_end:length], "little"))):
                if rx_profile is not None:
                    rx_profile["end_crc_reject" if end else "data_crc_reject"] += 1
                if trace_round is not None:
                    note_reject(trace_round, "end_crc" if end else "data_crc", index, received - len(buffer), received, frame_round, end)
                del buffer[0]
                continue
            if end:
                if anchors is not None:
                    anchors[count] = received - len(buffer)
                return received, True
            # CRC16 alone cannot authenticate the framing: if one payload
            # byte vanishes, the low CRC byte may move into the payload and
            # the high CRC byte plus the next frame's 'G' can accidentally
            # pass CRC16 (observed on a real 32 MiB GBA dump). Do not commit
            # a block until the *whole* next frame marker and its header are
            # present at the exact byte boundary.
            next_at = length
            if len(buffer) < next_at + magic_size:
                break
            if buffer[next_at:next_at + magic_size] != magic:
                # The candidate frame swallowed or skipped a byte. Discard
                # the candidate and resynchronize, then request retransmit.
                if rx_profile is not None:
                    rx_profile["boundary_magic_reject"] += 1
                if trace_round is not None:
                    note_reject(trace_round, "boundary_magic", index, received - len(buffer), received, frame_round, end)
                del buffer[0]
                continue
            if len(buffer) < next_at + overhead:
                break
            next_index, next_round, next_end = (unpack_compact(buffer, next_at + magic_size, first) if compact
                                               else HEADER.unpack_from(buffer, next_at + 4))
            # A short header has fewer explicit index bits. Require the exact
            # successor in the negotiated request bitmap, not just any in-window index.
            if compact:
                later = requested_mask >> (index - first + 1)
                expected_index = index + (later & -later).bit_length() if later else first
                expected_end = not later
            if (next_round != round_number or next_end not in (0, 1)
                    or not first <= next_index < first + count
                    or (next_end and next_index != first)
                    or (compact and (next_index != expected_index or next_end != expected_end))):
                if rx_profile is not None:
                    rx_profile["boundary_header_reject"] += 1
                if trace_round is not None:
                    note_reject(trace_round, "boundary_header", index, received - len(buffer), received, frame_round, end)
                del buffer[0]
                continue
            if next_end:
                # The last data frame must lead into a *valid* end marker.
                # A bad or absent end marker cannot certify its boundary.
                next_body = (HEADER.pack(next_index, next_round, next_end) if compact
                             else buffer[next_at + 4:next_at + header_end])
                next_crc = int.from_bytes(buffer[next_at + header_end:next_at + overhead], "little")
                if binascii.crc_hqx(next_body, 0xffff) != next_crc:
                    if rx_profile is not None:
                        rx_profile["boundary_end_crc_reject"] += 1
                    if trace_round is not None:
                        note_reject(trace_round, "boundary_end_crc", index, received - len(buffer), received, frame_round, end)
                    del buffer[0]
                    continue
            blocks[index] = bytes(body[HEADER.size:])
            if anchors is not None and anchors[index - first] == -1:
                anchors[index - first] = received - len(buffer)
                if inline_crc and short_frames is not None:
                    short_frames.observe_anchor(first, index - first)
            del buffer[:length]
    if rx_profile is not None:
        rx_profile["timeout_tail_bytes"] += len(buffer)
    return received, False


def receive_dump(wire, store, handle, length, log, stop, cancel, block_size=512, window=16, label="GBA", *, expected_block=None, fallback_before_payload=False, completion_handshake=False, rx_trace_path=None, compact=False, crc_repair=False, legacy_repair=False, inline_crc=False, fast_handoff=False, short_header=False, repair_capture_path=None, native_repair=None, native_rx=None, common_fast=False, common_repair=False):
    if common_repair and not common_fast:
        raise ValueError("Common repair requires common fast mode")
    if common_fast and not (label in COMMON_FAST_MODES.values() and
                            ((block_size, window) == (512, 128) or
                             (common_repair and label in ("SNES", "N64") and
                              (block_size, window) == (512, 1024))) and not fast_handoff and
                            not legacy_repair and repair_capture_path is None and
                            compact == crc_repair == inline_crc == short_header == common_repair and
                            (label != "N64" or completion_handshake)):
        raise ValueError("Invalid common 2M fast mode")
    native_allowed = (short_header and inline_crc and block_size == 512 and
                      repair_capture_path is None and
                      ((fast_handoff and label == "GBA") or common_repair))
    if native_rx is not None and not native_allowed:
        raise ValueError("Native RX requires mode 39 or common short repair without capture")
    read_chunk = native_rx.read if native_rx is not None else None
    hybrid_rx = native_rx if getattr(native_rx, "hybrid", False) else None
    packet_rx = native_rx if hybrid_rx is not None or getattr(native_rx, "packet32", False) else None
    if native_repair is not None and not native_allowed:
        raise ValueError("Live native repair requires mode 39 or common short repair without capture")
    capture = None
    if repair_capture_path is not None:
        if not (short_header and fast_handoff and inline_crc and block_size == 512 and label == "GBA"):
            raise ValueError("Repair capture requires mode 39")
        from gba_repair_capture import RepairCapture
        capture = RepairCapture(length, window)
    if short_header and not (fast_handoff or common_repair):
        raise ValueError("Short GBA header requires mode 39 handoff")
    if fast_handoff and not (inline_crc and label == "GBA" and (block_size, window) == (512, 1024)):
        raise ValueError("Fast GBA handoff requires mode 38")
    if inline_crc and (not crc_repair or not compact or legacy_repair):
        raise ValueError("Invalid inline CRC32 mode")
    if legacy_repair and not crc_repair:
        raise ValueError("Legacy repair handshake requires CRC32 repair")
    if crc_repair and not compact:
        raise ValueError("CRC32 repair requires compact GBA frames")
    if compact and not common_repair and (label != "GBA" or
                    ((block_size, window) != (256, 1024) and
                     not (inline_crc and (block_size, window) in ((512, 512), (512, 1024))))):
        raise ValueError("Compact GBA requires a negotiated 256 or 512 KiB window")
    overhead = 10 if short_header else 12 if inline_crc else 8 if compact else 12
    common_wide = common_repair and window == 1024
    max_window = 1024 if common_wide or (label == "GBA" and (block_size in (128, 256) or inline_crc)) else 512
    if not 1 <= window <= max_window:
        raise ValueError(f"2M window must contain 1 to {max_window} blocks")
    if expected_block is not None and len(expected_block) != block_size:
        raise ValueError("benchmark pattern must match the frame size")
    previous_baud, previous_timeout = wire.baudrate, wire.timeout
    started = time.perf_counter()
    begin_timing = getattr(store, "begin_2m_transfer", None)
    finish_timing = getattr(store, "finish_2m_transfer", None)
    storage_started = time.monotonic() if begin_timing is not None else None
    startup_us = finalize_us = 0
    host_stream_start_ns = host_stream_end_ns = host_rx_round_us = 0
    host_restore_us = 0
    finalize_started = None
    fast_confirmed = False
    resends = 0
    queries = recovered = rejected_batches = 0
    inline_attempted = inline_recovered = 0
    inline_double_recovered = inline_retry_recovered = 0
    inline_timeout_recovered = 0
    inline_overlap_us = inline_overlap_recovered = 0
    inline_overlap_multi = inline_overlap_double = 0
    repair_profile = {"candidate_scan_us": 0, "candidate_overlap_us": 0,
                      "digest_wait_us": 0, "window_writes": 0}
    overlap_repair = crc_repair and not legacy_repair
    commit_window = getattr(store, "commit_2m_window", None) if overlap_repair or common_fast else None
    ready_timeouts = reply_rounds = end_timeouts = 0
    timeout_missing_blocks = 0
    short_idle_timeouts = idle_timeout_nominal_ms = 0
    # Keep initial silence and ready negotiation at 450 ms. Shorten only
    # idle gaps after receiving data in GBA and common 512 KiB rounds.
    data_idle_ms = GBA_DATA_IDLE_MS if label == "GBA" or common_wide else DEFAULT_IDLE_MS
    rx_profile = dict.fromkeys(RX_PROFILE_KEYS, 0) if label == "GBA" or label in COMMON_FAST_MODES.values() else None
    trace = [] if label == "GBA" and rx_trace_path is not None else None
    trace_epoch = time.perf_counter_ns() if trace is not None else 0
    commit_us = reply_write_us = 0
    first = round_number = received = committed = 0
    ended = False
    stars = -1
    mask_bytes = 2
    while mask_bytes * 8 < window:
        mask_bytes *= 2
    reader_errors = [] if crc_repair else None
    first_fault = None
    first_silent = None
    last_exchange = "ready"
    phase = "setting 2000000 baud"
    try:
        try:
            wire.baudrate = 2_000_000
        except (OSError, ValueError) as exc:
            if not fallback_before_payload:
                raise
            # The reader will time out waiting for our ready ACK. No data
            # was sent. The caller scans for CRPC at the restored baud.
            log(f"[{label} 2M] COM driver rejected 2000000 baud: {exc}\n")
            return None
        wire.timeout = 0.02
        log(f"[{label} 2M] COM port set to 2000000 baud\n")
        phase = "waiting for the reader's 2M ready marker"
        deadline = time.monotonic() + 2.5
        while not ended and time.monotonic() < deadline:
            count, ended = receive_window(wire, 0xffffffff, 1, 0xff, {}, stop, cancel, block_size, label)
            received += count
            if not ended:
                ready_timeouts += 1
        if not ended:
            if fallback_before_payload:
                log(f"[{label} 2M] no ready marker; no ROM payload sent, returning to normal transfer\n")
                return None
            raise ProtocolError("reader did not confirm the switch to 2M")
        total = length // block_size
        if hybrid_rx is not None:
            phase = "preparing native hybrid RX round"
            hybrid_rx.prepare_round(min(window, total) * (block_size + overhead) + 6, 0)
        elif packet_rx is not None:
            phase = "setting native packet RX timeout"
            packet_rx.begin_payload()
        phase = "sending the 2M ready acknowledgement"
        ready = retry_reply(0xff, 0, mask_bytes)
        if wire.write(ready) != len(ready):
            raise ProtocolError(f"{label} 2M ready acknowledgement was not sent")
        # Start only after the ready exchange succeeds, but retain the
        # pre-baud-switch clock. No-ready N64 fallback keeps legacy timing.
        if begin_timing is not None:
            begin_timing(handle, storage_started)
        if fast_handoff or common_repair:
            host_stream_start_ns = time.perf_counter_ns()
            startup_us = int((time.perf_counter() - started) * 1_000_000)
        log(f"[{label} 2M] Reader confirmed at 2000000 baud\n")
        if expected_block is None:
            log("[")
            stars = 0
        for first in range(0, total, window):
            count = min(window, total - first)
            blocks = {}
            requested = count
            requested_mask = (1 << count) - 1 if trace is not None or compact else 0
            for round_number in range(MAX_ROUNDS):
                phase = "receiving frames"
                received = 0
                ended = False
                trace_round = new_round(first, count, round_number, requested_mask, trace_epoch) if trace is not None else None
                short_frames = None
                if inline_crc:
                    short_frames = repair.InlineFrames(count, block_size, round_number=round_number,
                                                       requested_mask=requested_mask, magic=SHORT_MAGIC if short_header else MAGIC,
                                                       native=native_repair.new_round() if native_repair is not None else None)
                elif crc_repair and round_number == 0:
                    short_frames = repair.ShortFrames(count)
                rx_started = time.perf_counter_ns() if short_header else 0
                received, ended = receive_window(
                    wire, first, count, round_number, blocks, stop, cancel,
                    block_size, label, data_idle_ms=data_idle_ms, rx_profile=rx_profile,
                    trace_round=trace_round, compact=compact, requested_mask=requested_mask, short_frames=short_frames,
                    reader_errors=reader_errors, inline_crc=inline_crc, short_header=short_header,
                    read_chunk=read_chunk)
                if short_header:
                    host_rx_round_us += (time.perf_counter_ns() - rx_started) // 1000
                mask = sum(1 << i for i in range(count) if first + i not in blocks)
                missing = mask.bit_count()
                if rx_profile is not None:
                    record_rx_round(rx_profile, requested, missing, block_size,
                                    received, ended, round_number, overhead,
                                    end_overhead=6 if short_header else 8 if inline_crc else None)
                if trace_round is not None:
                    finish_round(trace_round, mask, received, ended)
                    trace.append(trace_round)
                if crc_repair and not ended:
                    event = (f"window={first} round={round_number} received={received} "
                             f"missing={missing} after={last_exchange}")
                    if first_fault is None:
                        first_fault = "end marker missing: " + event
                    if not received and first_silent is None:
                        first_silent = event
                if short_frames is not None and inline_crc:
                    inline_overlap_us += short_frames.overlap_us
                    scan_started = time.perf_counter_ns()
                    if ended or (received and not reader_errors):
                        # The receiver has finished waiting. On timeout,
                        # repair only between validated data anchors.
                        # Legacy digest-query modes retain their end-marker
                        # requirement; no additional packet is sent here.
                        attempted, fixed = short_frames.recover(first, blocks, ended=ended)
                        inline_attempted += attempted
                        inline_recovered += fixed
                        inline_double_recovered += short_frames.double_recovered
                        inline_overlap_recovered += short_frames.overlap_recovered
                        inline_overlap_multi += short_frames.overlap_multi_recovered
                        inline_overlap_double += short_frames.overlap_double_recovered
                        if round_number:
                            inline_retry_recovered += fixed
                        if not ended:
                            inline_timeout_recovered += fixed
                    if short_frames.native is not None:
                        short_frames.native.close()
                    repair_profile["candidate_scan_us"] += (time.perf_counter_ns() - scan_started) // 1000
                    mask = sum(1 << i for i in range(count) if first + i not in blocks)
                    missing = mask.bit_count()
                elif short_frames is not None:
                    scan_started = time.perf_counter_ns()
                    if ended:
                        options = (short_frames.prepare(first, blocks) if overlap_repair
                                   else short_frames.candidates(first, blocks))
                    else:
                        options = {}
                    repair_profile["candidate_scan_us"] += (time.perf_counter_ns() - scan_started) // 1000
                    query_mask = sum(1 << (index - first) for index in options)
                    if query_mask or legacy_repair:
                        # Old firmware needs a query in every window. Reading a real digest
                        # for block zero of this window makes the turnaround explicit.
                        # No candidate is accepted for this compatibility probe.
                        query = retry_reply(repair.QUERY_ROUND, query_mask or 1, mask_bytes)
                        phase = "checking repair CRC32 batch"
                        fixed, fault = repair.confirm(
                            wire, first, options, query, blocks, stop, cancel,
                            deferred=overlap_repair, profile=repair_profile)
                        queries += len(options)
                        recovered += fixed
                        rejected_batches += bool(fault)
                        if fault and fault.startswith("AVR=") and not reader_errors:
                            reader_errors.append(fault)
                        if fault and first_fault is None:
                            first_fault = f"digest window={first} candidates={len(options)} {fault}"
                        last_exchange = f"digest window={first} fixed={fixed} status={fault or 'ok'}"
                    mask = sum(1 << i for i in range(count) if first + i not in blocks)
                    missing = mask.bit_count()
                if capture is not None and not capture.failed:
                    try:
                        capture.round(first, count, short_frames, mask, ended)
                        if not mask:
                            capture.finish_window(first, blocks)
                    except Exception:
                        capture.failed = True
                requested_mask = mask
                requested = missing
                reply_rounds += 1
                if not ended:
                    end_timeouts += 1
                    timeout_missing_blocks += missing
                    idle_ms = data_idle_ms if received else DEFAULT_IDLE_MS
                    idle_timeout_nominal_ms += idle_ms
                    if idle_ms < DEFAULT_IDLE_MS:
                        short_idle_timeouts += 1
                if mask and round_number == MAX_ROUNDS - 1:
                    raise ProtocolError(f"{label} 2M retry limit at block {first}")
                if not mask:
                    phase = "writing validated blocks"
                    commit_started = time.perf_counter_ns()
                    if commit_window is not None:
                        # All blocks were validated; retain write-before-ACK.
                        ordered = [blocks[index] for index in range(first, first + count)]
                        if any(len(block) != block_size for block in ordered):
                            raise ProtocolError(f"{label} 2M invalid validated block size")
                        if expected_block is not None and any(block != expected_block for block in ordered):
                            raise ProtocolError(f"{label} 2M benchmark data mismatch")
                        # Keep Storage's established 256 KiB write bound.
                        # For mode 37 both halves are validated before either
                        # is written, and both writes finish before the ACK.
                        write_blocks = 262144 // block_size
                        for start in range(0, count, write_blocks):
                            payload = b"".join(ordered[start:start+write_blocks])
                            if commit_window(handle, (first + start) * block_size, payload) != len(payload):
                                raise ProtocolError(f"{label} 2M window write failed at block {first + start}")
                            committed += len(payload)
                        repair_profile["window_writes"] += 1
                    else:
                        for index in range(first, first + count):
                            block = blocks[index]
                            if expected_block is not None and block != expected_block:
                                raise ProtocolError(f"2M benchmark data mismatch at block {index}")
                            payload = struct.pack("<BI", handle, index * block_size) + block
                            if store.dispatch(22, payload) != struct.pack("<BH", 0, block_size):
                                raise ProtocolError(f"{label} 2M file write failed at block {index}")
                            committed += block_size
                    commit_us += (time.perf_counter_ns() - commit_started) // 1000
                if hybrid_rx is not None:
                    # Select the next read strategy before the ACK starts
                    # the reader. The previous read has already completed.
                    phase = "preparing native hybrid RX round"
                    if mask:
                        hybrid_rx.prepare_round(missing * (block_size + overhead) + 6, round_number + 1)
                    elif first + count < total:
                        next_count = min(window, total - first - count)
                        hybrid_rx.prepare_round(next_count * (block_size + overhead) + 6, 0)
                    else:
                        hybrid_rx.end_payload()
                elif packet_rx is not None and not mask and first + count == total:
                    # The final successful reply releases the reader to send
                    # its handoff marker. Restore the original timeout first.
                    phase = "restoring native packet RX timeout"
                    packet_rx.end_payload()
                request = retry_reply(round_number, mask, mask_bytes)
                phase = f"sending reply (mask=0x{mask:04X})"
                reply_started = time.perf_counter_ns()
                if crc_repair and (not common_repair or common_wide):
                    repair.write_mask(wire, request)
                elif wire.write(request) != len(request):
                    raise ProtocolError(f"{label} 2M retry request was not sent")
                if crc_repair:
                    last_exchange = f"ack window={first} round={round_number} missing={missing}"
                reply_write_us += (time.perf_counter_ns() - reply_started) // 1000
                if not mask:
                    if expected_block is None:
                        completed_stars = committed * 19 // length
                        if completed_stars > stars:
                            log("*" * (completed_stars - stars))
                            stars = completed_stars
                    break
                resends += missing
        if completion_handshake:
            phase = "waiting for final N64 2M handoff marker"
            complete_n64_handoff(wire, stop, cancel)
            log("[N64 2M] Reader handoff marker received; acknowledgement sent\n")
        phase = "flushing the last reply"
        finalize_started = time.perf_counter()
        wire.flush()
        if fast_handoff:
            phase = "confirming final GBA acknowledgement"
            fast_confirmed = complete_gba_fast_finish(wire, stop, cancel)
            host_stream_end_ns = time.perf_counter_ns()
        else:
            if common_repair:
                host_stream_end_ns = time.perf_counter_ns()
            time.sleep(0.04)
    except Exception as exc:
        if stars >= 0:
            log("\n")
        if crc_repair:
            log(f"[{label} 2M repair failure] first_fault={first_fault} first_silent={first_silent} "
                f"reader={reader_errors} last_exchange={last_exchange} queried={queries} recovered={recovered} "
                f"rejected_batches={rejected_batches}\n")
        log(f"[{label} 2M] Failed while {phase}: {type(exc).__name__}: {exc}; "
            f"window_start={first}, round={round_number}, received={received}, "
            f"end_marker={ended}, saved={committed}\n")
        if native_rx is not None:
            log(f"[{label} 2M native RX failure] " + " ".join(f"{k}={v}" for k, v in native_rx.profile().items()) + "\n")
        raise
    finally:
        restore_started = time.perf_counter_ns() if short_header else 0
        try:
            if packet_rx is not None:
                packet_rx.end_payload()
        finally:
            wire.baudrate = previous_baud
            wire.timeout = previous_timeout
        if short_header:
            host_restore_us = (time.perf_counter_ns() - restore_started) // 1000
    finished = time.perf_counter()
    elapsed = finished - started
    # Match the successful Validated interval, including the initial
    # receive-only window and excluding later close/verification delays.
    if finish_timing is not None:
        finish_timing(handle, length, elapsed)
    if fast_handoff:
        finalize_us = int((finished - finalize_started) * 1_000_000)
    if expected_block is None:
        log("]\n")
    # Aggregate once, after the transfer. A receive_window False return
    # denotes its existing idle deadline, not necessarily a corrupt marker.
    log(f"[{label} 2M host profile] ready_timeouts={ready_timeouts} "
        f"reply_rounds={reply_rounds} end_timeouts={end_timeouts} "
        f"timeout_missing_blocks={timeout_missing_blocks} "
        f"idle_timeout_nominal_ms={idle_timeout_nominal_ms} "
        f"short_idle_timeouts={short_idle_timeouts} data_idle_ms={data_idle_ms} "
        f"commit_us={commit_us} reply_write_us={reply_write_us}\n")
    if rx_profile is not None:
        log(f"[{label} 2M RX profile] " +
            " ".join(f"{key}={value}" for key, value in rx_profile.items()) + "\n")
    log(f"[{label} 2M] Validated {length} bytes, retransmitted {resends} blocks, "
        f"{elapsed:.3f} s\n")
    if label in COMMON_FAST_MODES.values():
        log(f"[{label} 2M common fast] active={int(common_fast)} window_writes={repair_profile['window_writes']}\n")
    if fast_handoff:
        log(f"[GBA 2M fast handoff] startup_us={startup_us} finalize_us={finalize_us} "
            f"confirmed={int(fast_confirmed)}\n")
    if short_header:
        log(f"[{label} 2M host interval] ready_ack_done_to_finish_us={(host_stream_end_ns-host_stream_start_ns)//1000} "
            f"receive_round_us={host_rx_round_us} restore_us={host_restore_us}\n")
        if native_rx is not None:
            log(f"[{label} 2M native RX] active=1 " + " ".join(f"{k}={v}" for k, v in native_rx.profile().items()) + "\n")
        else:
            log(f"[{label} 2M native RX] active=0\n")
    if inline_crc:
        log(f"[{label} 2M CRC32 inline] attempted={inline_attempted} recovered={inline_recovered} "
            f"fallback={inline_attempted - inline_recovered} digest_queries=0 "
            f"double_recovered={inline_double_recovered} retry_recovered={inline_retry_recovered} "
            f"timeout_recovered={inline_timeout_recovered} "
            f"overlap_us={inline_overlap_us} overlap_recovered={inline_overlap_recovered} "
            f"overlap_multi_recovered={inline_overlap_multi} overlap_double_recovered={inline_overlap_double} "
            f"repair_us={repair_profile['candidate_scan_us']} window_writes={repair_profile['window_writes']}\n")
    elif crc_repair:
        log(f"[GBA 2M CRC32 repair] queried={queries} recovered={recovered} "
            f"fallback={queries - recovered} rejected_batches={rejected_batches}\n")
        if overlap_repair:
            log("[GBA 2M repair host] overlap=1 " +
                " ".join(f"{key}={value}" for key, value in repair_profile.items()) + "\n")
    if native_repair is not None:
        log(f"[{label} 2M native double] active=1 " +
            " ".join(f"{key}={value}" for key, value in native_repair.stats.items()) + "\n")
    if trace is not None:
        # Analysis and disk I/O happen after the last ACK and outside elapsed.
        # A diagnostic write failure must not invalidate a verified dump.
        try:
            write_trace(rx_trace_path, trace, length, block_size, window, elapsed, log, overhead=overhead)
        except Exception as exc:
            log(f"[GBA 2M RX trace] Could not save diagnostic: {exc}\n")
    if capture is not None:
        try:
            capture.write(repair_capture_path, log)
        except Exception as exc:
            log(f"[GBA 2M repair capture] Could not save diagnostic: {exc}\n")
    return elapsed, resends
