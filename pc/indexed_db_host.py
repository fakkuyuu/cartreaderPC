"""Body-relative, read-only access to OSCRIDX1 and original text databases.

The host protocol and game selection offsets refer to the record body,
not to the SD index prefix. Do not create a second on-disk database.
"""
import io
import re
from pathlib import Path
from indexed_text_db import DATABASES, MAGIC

INDEXED_NAMES = frozenset(kind + ".txt" for kind in DATABASES)
HEADER = re.compile(rb"OSCRIDX1,([0-9A-F]{8}),([0-9A-F]{8}),([0-9A-F]{8}),([0-9A-F]{8}) {18}\r\n")


def open_database_body(path):
    """Return (binary stream, logical size, indexed). Original files stay raw."""
    path = Path(path)
    f = path.open("rb")
    try:
        size = f.seek(0, 2)
        f.seek(0)
        if path.name.casefold() not in INDEXED_NAMES:
            return f, size, False
        header = f.read(64)
        if not header.startswith(MAGIC):
            f.seek(0)
            return f, size, False
        m = HEADER.fullmatch(header)
        if m is None:
            raise ValueError(f"{path.name}: invalid DB index header")
        primary, secondary, body_size, last = (int(v, 16) for v in m.groups())
        start = 64 + 32 * (primary + secondary)
        if not primary or not body_size or last >= body_size or start + body_size != size:
            raise ValueError(f"{path.name}: invalid DB index size; rebuild the index")
        f.seek(start)
        body = f.read(body_size)
        if len(body) != body_size:
            raise OSError(f"{path.name}: short DB read")
        f.close()
        return io.BytesIO(body), body_size, True
    except BaseException:
        f.close()
        raise


def database_candidates(path, letter):
    """List titles in original order with body-relative byte offsets."""
    stream, _, _ = open_database_body(path)
    matches = []
    with stream as database:
        while True:
            offset = database.tell()
            raw_name = database.readline()
            if not raw_name:
                break
            database.readline()
            database.readline()
            name = raw_name.rstrip(b"\r\n").decode("utf-8", errors="replace")
            first = name[:1].upper()
            if (letter == "#" and first not in "ABCDEFGHIJKLMNOPQRSTUVWXYZ") or first == letter:
                matches.append((name, offset))
    return matches


def expected_rom_crc(path, keys, title):
    """Resolve a unique full CRC from this cart's initial identification.

    NES/GBA allow scrolling past the first candidate. Require both the title
    actually selected and its identification key. N64 and SNES do not print
    a canonical title, so conflicting records must remain inconclusive.
    """
    kind = path.name.casefold()
    selected = kind in ("nes.txt", "gba.txt")
    if selected and not title:
        return None
    stream, _, _ = open_database_body(path)
    expected = None
    with stream as rows:
        for name in rows:
            data = rows.readline().rstrip(b"\r\n").split(b",")
            rows.readline()
            if len(data) < 2 or not re.fullmatch(rb"[0-9a-fA-F]{8}", data[0]):
                continue
            key = b",".join(data[1:3]) if kind == "snes.txt" else data[1]
            if key not in keys or (selected and name.decode("utf-8", errors="replace").strip() != title):
                continue
            crc = data[0].decode("ascii").upper()
            if expected is not None and expected != crc:
                return None
            expected = crc
    return expected


def lookup_rom_title(path, crc_text):
    """Match full CRC in the first metadata field of an indexed DB."""
    stream, _, indexed = open_database_body(path)
    with stream as rows:
        if indexed:
            key = crc_text.encode("ascii")
            while True:
                name = rows.readline()
                if not name:
                    return None
                data = rows.readline().rstrip(b"\r\n")
                rows.readline()
                if data.split(b",", 1)[0] == key:
                    return name.decode("utf-8", errors="replace").strip()
        # On these DBs the second CRC (or ID) identifies the cart, not the
        # entire ROM. Plain and indexed records must agree on the first field.
        first_only = Path(path).name.casefold() in ("nes.txt", "n64.txt", "gba.txt", "snes.txt")
        previous = ""
        for row in rows:
            line = row.decode("utf-8", errors="replace").strip()
            fields = line.upper().split(",")
            if crc_text in (fields[:1] if first_only else fields):
                return previous
            if line:
                previous = line
    return None
