"""GBA compact8 CRC32 repair. Only a whole, CRC-checked digest batch can confirm a repair."""
import binascii
import struct
import time

from protocol import ProtocolError

QUERY_ROUND = 0x80
MAX_QUERY = 128
TABLE = tuple(binascii.crc_hqx(bytes([b]), 0) for b in range(256))
REVERSE = {crc & 255: i for i, crc in enumerate(TABLE)}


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

    def prepare(self, first, blocks):
        # Only scan boundaries before asking the AVR for CRC32.
        result = {}
        for index, args in self._short_candidates(first, blocks):
            result[index] = args
            if len(result) == MAX_QUERY:
                break
        return result


def insertions(short, state, target):
    """CRC16 state on either side determines at most one inserted byte per position."""
    if len(short) != 255:
        return set()
    backward = [target]
    for byte in reversed(short):
        index = REVERSE[target & 255]
        target = ((index ^ byte) << 8) | ((target ^ TABLE[index]) >> 8)
        backward.append(target)
    options = set()
    for pos, wanted in enumerate(reversed(backward)):
        shifted = (state << 8) & 65535
        index = REVERSE[wanted & 255]
        if shifted ^ TABLE[index] == wanted:
            value = index ^ (state >> 8)
            options.add(bytes(short[:pos]) + bytes([value]) + bytes(short[pos:]))
        if pos < 255:
            state = shifted ^ TABLE[(state >> 8) ^ short[pos]]
    return options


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
        options = {index: insertions(*args) for index, args in options.items()}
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
