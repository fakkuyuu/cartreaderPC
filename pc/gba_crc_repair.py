"""GBA compact8 CRC32 repair. Only a whole, CRC-checked digest batch can confirm a repair."""
import binascii
import struct
import time

from protocol import ProtocolError

QUERY_ROUND = 0x80
MAX_QUERY = 128
TABLE = tuple(binascii.crc_hqx(bytes([b]), 0) for b in range(256))
REVERSE = {crc & 255: i for i, crc in enumerate(TABLE)}
# Host-only lookup tables. A is the linear CRC16 update with a zero byte.
# INVERSE_ZERO[c] = A^-1(c); MOVE_ZERO[b] = A^-1(TABLE[b]) ^ TABLE[b].
# About 2.5 MiB of Python objects, with no firmware RAM or wire-format change.
INVERSE_ZERO = tuple((REVERSE[c & 255] << 8) |
                     ((c ^ TABLE[REVERSE[c & 255]]) >> 8)
                     for c in range(65536))
MOVE_ZERO = tuple((b << 8) ^ TABLE[b] for b in range(256))
BYTE_VALUES = tuple(bytes([b]) for b in range(256))
# CRC16 of exactly two consecutive bytes, with zero seed, is bijective.
# A two-byte insertion has one possible pair at each insertion position.
MOVE_TWO = tuple(binascii.crc_hqx(b"\x00", TABLE[b]) ^ (b << 8)
                 for b in range(256))
PAIR_VALUES = tuple(((REVERSE[v & 255] << 8) |
                     ((v ^ TABLE[REVERSE[v & 255]]) >> 8)).to_bytes(2, "big")
                    for v in INVERSE_ZERO)


class ShortFrames:
    def __init__(self, count):
        self.anchors = [-1] * (count + 1)
        self.raw = bytearray()
        self.limit = count * 264 + 8

    def append(self, chunk):
        if self.raw is not None:
            if len(self.raw) + len(chunk) <= self.limit:
                self.raw.extend(chunk)
            else:
                self.raw = None

    def _short_candidates(self, first, blocks):
        if self.raw is None:
            return
        # Only isolated gaps between two actually validated frame starts.
        for i in range(1, len(self.anchors) - 1):
            left, _, right = self.anchors[i-1:i+2]
            index = first + i
            if index in blocks or left < 0 or right - left != 264 + 263:
                continue
            frame = self.raw[left + 264:right]
            if frame[:6] != b"GB2M" + struct.pack("<H", index & 1023):
                continue
            seed = binascii.crc_hqx(struct.pack("<IBB", index, 0, 0), 0xffff)
            yield index, (bytes(frame[6:-2]), seed, int.from_bytes(frame[-2:], "little"))

    def candidates(self, first, blocks):
        # Preserve the eager mode-32 path and existing callers.
        result = {}
        for index, args in self._short_candidates(first, blocks):
            options = insertions(*args)
            if options:
                result[index] = options
                if len(result) == MAX_QUERY:
                    break
        return result

    def _span(self, first, start, end, count):
        """Find one unambiguous partition of an anchored, short missing run.

        Each frame must be complete or exactly one byte short. Only exact
        headers or a one-byte deletion of the expected header are allowed.
        Full payloads must pass the original CRC16, and short payloads will
        be reconstructed against their original CRC16 after the query.
        Reject the entire span if its frame boundaries are ambiguous.
        """
        if not 1 <= count <= 8 or not count * 263 <= end - start <= count * 264:
            return None
        paths = []

        def walk(index, at, remaining, frames):
            if len(paths) > 1:
                return
            if not remaining:
                if at == end:
                    paths.append(frames)
                return
            header = b"GB2M" + struct.pack("<H", index & 1023)
            seed = binascii.crc_hqx(struct.pack("<IBB", index, 0, 0), 0xffff)
            for size in (264, 263):
                after = at + size
                if not (remaining - 1) * 263 <= end - after <= (remaining - 1) * 264:
                    continue
                frame = self.raw[at:after]
                target = int.from_bytes(frame[-2:], "little")
                variants = []
                if frame[:6] == header:
                    payload = bytes(frame[6:-2])
                    if size == 263 or binascii.crc_hqx(payload, seed) == target:
                        variants.append((payload, seed, target))
                # Header deletion: the intact 256-byte payload and both
                # original CRC16 bytes survive. Test all six deletion
                # positions but keep only one copy of the same payload.
                if size == 263 and any(frame[:5] == header[:i] + header[i+1:] for i in range(6)):
                    payload = bytes(frame[5:-2])
                    if binascii.crc_hqx(payload, seed) == target:
                        variants.append((payload, seed, target))
                if variants:
                    walk(index + 1, after, remaining - 1,
                         frames + [(index, tuple(variants))])

        walk(first, start, count, [])
        return paths[0] if len(paths) == 1 else None

    def prepare(self, first, blocks):
        # Mode 33 only. Validated starts and the CRC-checked end marker
        # bound every missing run. Offset zero is the only possible start
        # of a leading run; all frame lengths/headers must still match.
        result = {}
        if self.raw is None:
            return result
        left_index, left_at = -1, -264
        for right_index, right_at in enumerate(self.anchors):
            if right_at < 0:
                continue
            count = right_index - left_index - 1
            start = left_at + 264
            if count and 0 <= start <= right_at <= len(self.raw):
                span = self._span(first + left_index + 1, start, right_at, count)
                if span is not None:
                    for index, variants in span:
                        if index not in blocks:
                            result[index] = variants
                            if len(result) == MAX_QUERY:
                                return result
            left_index, left_at = right_index, right_at
        return result


class InlineFrames(ShortFrames):
    """Modes 34/35: independently verify repairs in initial and retry rounds.

    With a valid end marker, uniquely partitioned missing runs can be
    repaired as before. After an idle timeout only runs bounded by two
    validated data frames are eligible: neither the assumed origin nor
    the unconfirmed tail can establish a trustworthy boundary.
    In addition to one-byte losses, try adjacent two-byte payload deletion,
    two header deletions, or one header and one payload deletion. Arbitrary
    separated payload deletions, damaged checksums and ambiguous candidates
    remain full retries. Both original complete checksums are required.
    """
    FRAME = 268
    OVERLAP_MAX_SPAN = 4
    OVERLAP_MAX_DOUBLE = 1

    def __init__(self, count, block_size=256, *, round_number=0, requested_mask=None, magic=b"GB2M", native=None):
        if block_size not in (256, 512):
            raise ValueError("Invalid inline frame size")
        super().__init__(count)
        self.block_size = block_size
        if magic not in (b"GB2M", b"GB"):
            raise ValueError("Invalid inline frame magic")
        self.magic = magic
        self.native = native
        self.HEADER_SIZE = len(magic) + 2
        self.FRAME = block_size + self.HEADER_SIZE + 6
        self.round_number = round_number
        # Keep full-window anchor indexes for receive_window and the trace.
        # Partition only the ordered subset that was actually transmitted.
        self.positions = (list(range(count)) if requested_mask is None or round_number == 0
                          else [i for i in range(count) if requested_mask & (1 << i)])
        self.limit = len(self.positions) * self.FRAME + self.HEADER_SIZE + 2
        self.positions.append(count)
        self.double_recovered = 0
        # Cache only small, bounded spans during reception.
        # These are proposals, not accepted blocks. The final traversal
        # must encounter the exact same two validated data anchors.
        self._rank = {relative: rank for rank, relative in enumerate(self.positions[:-1])}
        self._last_anchor = (-1, -1)
        self._staged = {}
        self.overlap_us = 0
        self.overlap_recovered = 0
        self.overlap_multi_recovered = 0
        self.overlap_double_recovered = 0

    @staticmethod
    def _header_short(frame, header, lost):
        size = len(header)
        if lost == 1:
            return any(frame[:size-1] == header[:i] + header[i+1:] for i in range(size))
        if lost == 2:
            return any(frame[:size-2] == header[:i] + header[i+1:j] + header[j+1:]
                       for i in range(size-1) for j in range(i+1, size))
        return False

    @staticmethod
    def _variants(frame, header, seed, block_size=256):
        target16 = int.from_bytes(frame[-6:-4], "little")
        target32 = int.from_bytes(frame[-4:], "little")
        matches = set()
        size = len(header)
        lost = block_size + size + 6 - len(frame)
        if not 0 <= lost <= 2:
            return matches
        if frame[:size] == header:
            payload = bytes(frame[size:-6])
            if lost == 0:
                if binascii.crc_hqx(payload, seed) == target16:
                    matches.add(payload)
            elif lost == 1:
                matches.update(insertions(payload, seed, target16))
            else:
                matches.update(adjacent_insertions(payload, seed, target16, target32))
        if lost >= 1 and InlineFrames._header_short(frame, header, 1):
            payload = bytes(frame[size-1:-6])
            if lost == 1:
                if binascii.crc_hqx(payload, seed) == target16:
                    matches.add(payload)
            else:
                matches.update(insertions(payload, seed, target16))
        if lost == 2 and InlineFrames._header_short(frame, header, 2):
            payload = bytes(frame[size-2:-6])
            if binascii.crc_hqx(payload, seed) == target16:
                matches.add(payload)
        return {payload for payload in matches
                if len(payload) == block_size and binascii.crc_hqx(payload, seed) == target16
                and binascii.crc32(payload) == target32}

    def _inline_span(self, first, start, end, positions, max_loss=1, verify=False):
        count = len(positions)
        if not 1 <= count <= 8 or not count * (self.FRAME - max_loss) <= end - start <= count * self.FRAME:
            return None
        paths = []
        checks = {}
        exhausted = False

        def walk(at, remaining, frames):
            nonlocal exhausted
            if len(paths) > 1 or exhausted:
                return
            if not remaining:
                if at == end:
                    paths.append(frames)
                return
            index = first + positions[count - remaining]
            header = self.magic + struct.pack("<H", (index & 1023) | (self.round_number << 10))
            seed = binascii.crc_hqx(struct.pack("<IBB", index, self.round_number, 0), 0xffff)
            for lost in range(max_loss + 1):
                after = at + self.FRAME - lost
                if not (remaining - 1) * (self.FRAME - max_loss) <= end - after <= (remaining - 1) * self.FRAME:
                    continue
                frame = self.raw[at:after]
                # Match actual requested indexes, including nonconsecutive
                # retry masks. A shortened header must be a subsequence.
                header_ok = (frame[:self.HEADER_SIZE] == header or
                             (lost >= 1 and self._header_short(frame, header, 1)) or
                             (lost == 2 and self._header_short(frame, header, 2)))
                if not header_ok:
                    continue
                if verify:
                    # Structural ambiguity alone can hide a valid run when
                    # a header lost two bytes. Try a bounded search in which
                    # every edge must have one payload matching both CRCs.
                    # A budget exhaustion invalidates the entire search.
                    key = (index, at, after)
                    if key not in checks:
                        if len(checks) >= 24:
                            exhausted = True
                            return
                        checks[key] = len(self._variants(frame, header, seed, self.block_size)) == 1
                    if not checks[key]:
                        continue
                walk(after, remaining - 1, frames + [(index, frame, header, seed)])

        walk(start, count, [])
        return paths[0] if len(paths) == 1 and not exhausted else None

    def _candidate_list(self, key, span, *, staged=False, blocks=None):
        # Keep the legacy partition and candidate rules, including the
        # CRC-assisted partition search, unchanged. Native work is offered
        # only for a complete header and exactly two payload deletions
        # after the original candidate set is empty.
        candidates = []
        for index, frame, header, seed in span:
            if blocks is not None and index in blocks:
                continue
            matches = self._variants(frame, header, seed, self.block_size)
            if self.native is not None:
                self.native.offer(key, index, frame, header, seed, matches, staged=staged)
            candidates.append((index, len(frame), matches))
        return candidates

    def observe_anchor(self, first, relative):
        """Stage bounded, uniquely framed gaps while the UART is receiving.

        Match the final traversal's structural search order exactly.
        Limit the receive path to four frames and at most one two-byte
        deletion. CRC-assisted partition search and larger gaps remain
        deferred until the round ends. No payload is added to blocks here.
        """
        rank = self._rank[relative]
        at = self.anchors[relative]
        left_rank, left_at = self._last_anchor
        self._last_anchor = (rank, at)
        count = rank - left_rank - 1
        if self.raw is None or left_rank < 0 or not 1 <= count <= self.OVERLAP_MAX_SPAN:
            return
        start = left_at + self.FRAME
        deficit = count * self.FRAME - (at - start)
        if not (0 <= start <= at <= len(self.raw) and
                0 <= deficit <= count + self.OVERLAP_MAX_DOUBLE):
            return
        started = time.perf_counter_ns()
        positions = self.positions[left_rank+1:rank]
        span = self._inline_span(first, start, at, positions)
        if span is None and deficit >= 2:
            span = self._inline_span(first, start, at, positions, max_loss=2)
        key = (first, left_rank, rank, left_at, at)
        if (span is not None and
                sum(len(frame) == self.FRAME - 2 for _, frame, _, _ in span)
                <= self.OVERLAP_MAX_DOUBLE):
            self._staged[key] = self._candidate_list(key, span, staged=True)
        elif span is None and self.native is not None and count >= 2 and deficit >= 2:
            # The normal structural search was inconclusive. Give the same
            # bounded worker an immutable copy of this authenticated span.
            # Do not change the legacy staging or accept a worker result here.
            self.native.offer_span(key, self.raw[start:at],
                                   tuple(first+i for i in positions),
                                   self.round_number, staged=True)
        self.overlap_us += (time.perf_counter_ns() - started) // 1000

    def recover(self, first, blocks, *, ended=True):
        if self.native is not None:
            self.native.begin_recovery()
        attempted = recovered = 0
        if self.raw is None:
            return attempted, recovered
        left_rank, left_at = -1, -self.FRAME
        for right_rank, relative in enumerate(self.positions):
            # Never treat the captured byte count or a partial end marker
            # as an authenticated right anchor after a timeout.
            if not ended and relative == self.positions[-1]:
                break
            right_at = self.anchors[relative]
            if right_at < 0:
                continue
            count = right_rank - left_rank - 1
            start = left_at + self.FRAME
            if (count and (ended or left_rank >= 0)
                    and 0 <= start <= right_at <= len(self.raw)):
                positions = self.positions[left_rank+1:right_rank]
                key = (first, left_rank, right_rank, left_at, right_at)
                candidates = self._staged.get(key)
                overlapped = candidates is not None
                if not overlapped:
                    # Preserve the inexpensive, proven single-loss partition.
                    # Only broaden the search when at least two bytes are missing.
                    span = self._inline_span(first, start, right_at, positions)
                    if span is None and count * self.FRAME - (right_at - start) >= 2:
                        span = self._inline_span(first, start, right_at, positions, max_loss=2)
                        if span is None and count > 1:
                            span = self._inline_span(first, start, right_at, positions,
                                                     max_loss=2, verify=True)
                    if span is None and self.native is not None and count >= 2:
                        # All legacy partition paths failed. Only a complete,
                        # unique, dual-CRC-validated partition may add blocks.
                        self.native.offer_span(key, self.raw[start:right_at],
                                               tuple(first+i for i in positions),
                                               self.round_number, staged=False)
                        candidates, overlapped = self.native.resolve_span(key, blocks)
                    else:
                        candidates = ([] if span is None else
                                      self._candidate_list(key, span, blocks=blocks))
                for index, frame_len, matches in candidates:
                    if index in blocks:
                        continue
                    attempted += 1
                    if self.native is not None and not matches:
                        matches = self.native.resolve(key, index, matches)
                    if len(matches) == 1:
                        blocks[index] = next(iter(matches))
                        recovered += 1
                        if frame_len == self.FRAME - 2:
                            self.double_recovered += 1
                        if overlapped:
                            self.overlap_recovered += 1
                            if count > 1:
                                self.overlap_multi_recovered += 1
                            if frame_len == self.FRAME - 2:
                                self.overlap_double_recovered += 1
            left_rank, left_at = right_rank, right_at
        return attempted, recovered


def insertions(short, state, target):
    """Find exactly the same CRC16-compatible insertions in one reverse pass.

    At insertion position p, delta is the required contribution of the
    inserted byte, relative to inserting zero. It is valid precisely when
    A^-1(delta) has a zero low byte; the high byte is the inserted value.
    Moving the insertion one place left across byte b transforms delta
    into A^-1(delta) ^ MOVE_ZERO[b]. Start at the end using the native
    CRC16 routine rather than constructing forward/backward state arrays.
    The caller must still confirm each candidate with the original CRC32.
    """
    if len(short) not in (255, 511):
        return set()
    delta = target ^ binascii.crc_hqx(b"\x00", binascii.crc_hqx(short, state))
    options = set()
    pos = len(short)
    for byte in reversed(short):
        inverse = INVERSE_ZERO[delta]
        if not inverse & 255:
            options.add(bytes(short[:pos]) + BYTE_VALUES[inverse >> 8] + bytes(short[pos:]))
        delta = inverse ^ MOVE_ZERO[byte]
        pos -= 1
    inverse = INVERSE_ZERO[delta]
    if not inverse & 255:
        options.add(BYTE_VALUES[inverse >> 8] + bytes(short))
    return options


def adjacent_insertions(short, state, target, target32):
    """Find all adjacent two-byte insertions matching both original CRCs.

    Start with two zero bytes appended, then move that insertion pair to
    the left one byte at a time using the CRC16 inverse-zero recurrence.
    For every position the unique CRC16-compatible pair comes from
    PAIR_VALUES. CRC32 rejects the other positions; never choose a first
    match, since duplicate or ambiguous candidates must be distinguished.
    """
    if len(short) not in (254, 510):
        return set()
    delta = target ^ binascii.crc_hqx(b"\x00\x00", binascii.crc_hqx(short, state))
    options = set()
    pos = len(short)
    for byte in reversed(short):
        candidate = short[:pos] + PAIR_VALUES[delta] + short[pos:]
        if binascii.crc32(candidate) == target32 and binascii.crc_hqx(candidate, state) == target:
            options.add(candidate)
        delta = INVERSE_ZERO[delta] ^ MOVE_TWO[byte]
        pos -= 1
    candidate = PAIR_VALUES[delta] + short
    if binascii.crc32(candidate) == target32 and binascii.crc_hqx(candidate, state) == target:
        options.add(candidate)
    return options


def prepared_options(variants):
    """Return only candidates with the original full CRC16."""
    result = set()
    for payload, seed, target in variants:
        if len(payload) == 255:
            result.update(insertions(payload, seed, target))
        elif len(payload) == 256 and binascii.crc_hqx(payload, seed) == target:
            result.add(payload)
    return result


FAULT_MAGIC = b"GB2M\xff\xff"
FAULT_SIZE = 12
FAULT_CODES = {1: "uart", 2: "timeout", 3: "magic", 4: "round", 5: "crc16",
               6: "range", 7: "empty_query"}


def reader_fault(packet):
    if len(packet) < FAULT_SIZE or not packet.startswith(FAULT_MAGIC):
        return None
    status = packet[4:10]
    if binascii.crc_hqx(status, 0xffff) != int.from_bytes(packet[10:12], "little"):
        return None
    _, _, rnd, received, code, detail = status
    if code in FAULT_CODES:
        return f"AVR={FAULT_CODES[code]} round={rnd} control_bytes={received} detail=0x{detail:02x}"
    return None


def write_mask(wire, request):
    # Let the AVR enter its direct-UART receive loop before the bulk of the
    # 132-byte reply arrives. Applies only to negotiated repair transfers.
    for part in (request[:1], request[1:]):
        if wire.write(part) != len(part):
            raise ProtocolError("GBA CRC32 control packet write failed")
        if len(part) == 1:
            time.sleep(0.001)


def confirm(wire, first, options, request, blocks, stop, cancel, *, deferred=False, profile=None):
    """Request mask uses ascending indices. Bind the response CRC to this exact mask."""
    write_mask(wire, request)
    # An old-mode empty-window probe requests exactly one digest.
    size = 8 + 4 * max(1, len(options)) + 2
    packet = bytearray()
    deadline = time.monotonic() + 0.45
    if deferred:
        started = time.perf_counter_ns()
        # Retain even empty sets: all requested digests are in index order.
        options = {index: prepared_options(variants) for index, variants in options.items()}
        if profile is not None:
            profile["candidate_overlap_us"] += (time.perf_counter_ns() - started) // 1000
    receive_started = time.perf_counter_ns()
    while len(packet) < size and time.monotonic() < deadline:
        if stop.is_set() or (cancel is not None and cancel.is_set()):
            raise ProtocolError("GBA CRC32 repair cancelled")
        chunk = wire.read(size - len(packet))
        if chunk:
            packet.extend(chunk)
            deadline = time.monotonic() + 0.10
    if profile is not None:
        profile["digest_wait_us"] += (time.perf_counter_ns() - receive_started) // 1000
    fault = reader_fault(packet)
    if fault:
        return 0, fault
    if len(packet) != size:
        return 0, f"digest_bytes={len(packet)}/{size}"
    if packet[:8] != b"GCR1" + struct.pack("<I", first):
        return 0, "digest_header"
    if binascii.crc_hqx(request[2:-2] + packet[:-2], 0xffff) != int.from_bytes(packet[-2:], "little"):
        return 0, "digest_crc16"
    recovered = 0
    for index, (digest,) in zip(sorted(options), struct.iter_unpack("<I", packet[8:-2])):
        matches = [data for data in options[index] if binascii.crc32(data) == digest]
        if len(matches) == 1:
            blocks[index] = matches[0]
            recovered += 1
    return recovered, None
