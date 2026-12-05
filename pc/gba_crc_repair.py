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
    """Modes 34/35: validate both received CRCs without a digest query.

    Only use the initial consecutive round and a CRC-checked end marker.
    Recover complete or single-deletion frames within uniquely partitioned
    missing runs of at most eight frames. Unverified and ambiguous
    reconstructions remain full retries.
    """
    FRAME = 268

    def __init__(self, count, block_size=256):
        if block_size not in (256, 512):
            raise ValueError("Invalid inline frame size")
        super().__init__(count)
        self.block_size = block_size
        self.FRAME = block_size + 12
        self.limit = count * self.FRAME + 8

    @staticmethod
    def _variants(frame, header, seed, block_size=256):
        target16 = int.from_bytes(frame[-6:-4], "little")
        target32 = int.from_bytes(frame[-4:], "little")
        matches = set()
        if frame[:6] == header:
            payload = bytes(frame[6:-6])
            if len(payload) == block_size:
                if binascii.crc_hqx(payload, seed) == target16:
                    matches.add(payload)
            elif len(payload) == block_size - 1:
                matches.update(insertions(payload, seed, target16))
        if len(frame) == block_size + 11 and any(frame[:5] == header[:i] + header[i+1:] for i in range(6)):
            payload = bytes(frame[5:-6])
            if binascii.crc_hqx(payload, seed) == target16:
                matches.add(payload)
        # Never accept a guess merely because the 16-bit checksum matches.
        return {payload for payload in matches
                if len(payload) == block_size and binascii.crc_hqx(payload, seed) == target16
                and binascii.crc32(payload) == target32}

    def _inline_span(self, first, start, end, count):
        if not 1 <= count <= 8 or not count * (self.FRAME - 1) <= end - start <= count * self.FRAME:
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
            for size in (self.FRAME, self.FRAME - 1):
                after = at + size
                if not (remaining - 1) * (self.FRAME - 1) <= end - after <= (remaining - 1) * self.FRAME:
                    continue
                frame = self.raw[at:after]
                # Determine framing before accepting any payload. If a
                # trailer is damaged, other frames in the same uniquely
                # partitioned run may still be independently recoverable.
                header_ok = frame[:6] == header or (
                    size == self.FRAME - 1 and any(frame[:5] == header[:i] + header[i+1:] for i in range(6)))
                if header_ok:
                    walk(index + 1, after, remaining - 1, frames + [(index, frame, header, seed)])

        walk(first, start, count, [])
        return paths[0] if len(paths) == 1 else None

    def recover(self, first, blocks):
        attempted = recovered = 0
        if self.raw is None:
            return attempted, recovered
        left_index, left_at = -1, -self.FRAME
        for right_index, right_at in enumerate(self.anchors):
            if right_at < 0:
                continue
            count = right_index - left_index - 1
            start = left_at + self.FRAME
            if count and 0 <= start <= right_at <= len(self.raw):
                span = self._inline_span(first + left_index + 1, start, right_at, count)
                if span is not None:
                    for index, frame, header, seed in span:
                        if index in blocks:
                            continue
                        attempted += 1
                        matches = self._variants(frame, header, seed, self.block_size)
                        if len(matches) == 1:
                            blocks[index] = next(iter(matches))
                            recovered += 1
            left_index, left_at = right_index, right_at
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
