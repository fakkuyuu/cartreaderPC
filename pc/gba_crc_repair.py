"""Mode 32, GBA compact8. Only a whole, CRC-checked digest batch can confirm a repair."""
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

    def candidates(self, first, blocks):
        result = {}
        if self.raw is None:
            return result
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
            options = insertions(frame[6:-2], seed, int.from_bytes(frame[-2:], "little"))
            if options:
                result[index] = options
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


def confirm(wire, first, options, request, blocks, stop, cancel):
    """Request mask uses ascending indices. Bind the response CRC to this exact mask."""
    if wire.write(request) != len(request):
        raise ProtocolError("GBA CRC32 repair request write failed")
    if not options:
        return 0, 0
    size = 8 + 4 * len(options) + 2
    packet = bytearray()
    deadline = time.monotonic() + 0.45
    while len(packet) < size and time.monotonic() < deadline:
        if stop.is_set() or (cancel is not None and cancel.is_set()):
            raise ProtocolError("GBA CRC32 repair cancelled")
        chunk = wire.read(size - len(packet))
        if chunk:
            packet.extend(chunk)
            deadline = time.monotonic() + 0.10
    if (len(packet) != size or packet[:8] != b"GCR1" + struct.pack("<I", first)
            or binascii.crc_hqx(request[2:-2] + packet[:-2], 0xffff)
            != int.from_bytes(packet[-2:], "little")):
        return 0, 1
    recovered = 0
    for index, (digest,) in zip(sorted(options), struct.iter_unpack("<I", packet[8:-2])):
        matches = [data for data in options[index] if binascii.crc32(data) == digest]
        if len(matches) == 1:
            blocks[index] = matches[0]
            recovered += 1
    return recovered, 0
