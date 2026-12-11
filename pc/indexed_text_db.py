"""Build editable, indexed OSCR text databases for the physical SD card.

The index and its original three-line record body are in ONE .txt file.
Regenerate after editing records. This is not a PC virtual-SD DB replacement.
"""
from pathlib import Path
import argparse
import re

DATABASES = ("nes", "snes", "gba", "n64", "gb", "md", "32x", "gg", "sms",
             "sg1000", "pce", "ws", "vb", "st",
             "5200", "colv", "cps3", "intv", "jag", "lynx", "pcw", "pkmn",
             "wsv", "loopy")
MAGIC = b"OSCRIDX1"
HEX8 = re.compile(rb"[0-9A-F]{8}")
HEX4 = re.compile(rb"[0-9A-F]{4}")

def parse_records(raw):
    # Split on LF only: preserve name bytes and any other characters.
    rows = raw.replace(b"\r\n", b"\n").split(b"\n")
    if rows and rows[0].startswith(MAGIC + b","):
        fields = rows[0].split(b",")
        if len(fields) != 5:
            raise ValueError("Malformed index header")
        count = int(fields[1], 16) + int(fields[2], 16)
        if count < 1 or count >= len(rows):
            raise ValueError("Malformed index record count")
        rows = rows[1+count:]
    while rows and rows[-1] == b"":
        rows.pop()
    if not rows or len(rows) % 3 != 2:
        raise ValueError("Expected name, metadata, blank line records")
    records = []
    for i in range(0, len(rows), 3):
        name, meta = rows[i:i+2]
        if not name or not meta or b"\r" in name or b"\r" in meta or (
                i+2 < len(rows) and rows[i+2]):
            raise ValueError(f"Malformed record at line {i+1}")
        records.append((name, meta))
    return records

def secondary_key(kind, fields):
    if kind in ("nes", "n64"):
        key = fields[1]
        if not HEX8.fullmatch(key):
            raise ValueError("Invalid secondary CRC")
        return key
    if kind == "gba":
        key = fields[1]
        if len(key) != 4 or any(c < 32 or c > 126 or c == 44 for c in key):
            raise ValueError("Invalid game ID")
        return key
    if kind == "snes":
        if not HEX4.fullmatch(fields[1]) or not HEX8.fullmatch(fields[2]):
            raise ValueError("Invalid SNES checksum/header CRC")
        return fields[1] + fields[2]
    return None

def add_key(index, key, pos):
    if key is None:
        return
    if key in index:
        index[key] = (index[key][0], False)
    else:
        index[key] = (pos, True)

def index_rows(index):
    return b"".join(key.ljust(12, b" ") + b"," +
        f"{pos:08X},{int(unique)}".encode("ascii") + b" "*7 + b"\r\n"
        for key, (pos, unique) in sorted(index.items()))

def build(kind, raw):
    if kind not in DATABASES:
        raise ValueError("Unsupported database")
    records = parse_records(raw)
    primary, secondary = {}, {}
    body = bytearray()
    for name, meta in records:
        fields = meta.split(b",")
        if not HEX8.fullmatch(fields[0]):
            raise ValueError(f"{kind}: invalid full CRC: {fields[0]!r}")
        pos = len(body)
        add_key(primary, fields[0], pos)
        add_key(secondary, secondary_key(kind, fields), pos)
        body.extend(name + b"\r\n" + meta + b"\r\n\r\n")
    header = (MAGIC + f",{len(primary):08X},{len(secondary):08X},{len(body):08X},{pos:08X}"
              .encode("ascii")).ljust(62, b" ") + b"\r\n"
    result = header + index_rows(primary) + index_rows(secondary) + body
    assert len(header) == 64
    assert len(result) == 64 + 32*(len(primary)+len(secondary)) + len(body)
    return bytes(result)

def convert(source, destination):
    source, destination = Path(source), Path(destination)
    if source.resolve() == destination.resolve():
        raise ValueError("Choose a different destination to protect the editable originals")
    files = []
    # Validate and convert everything before replacing any output files.
    for kind in DATABASES:
        path = source / (kind + ".txt")
        if path.is_file():
            files.append((path.name, build(kind, path.read_bytes())))
    if not files:
        raise ValueError("No supported database .txt files found")
    destination.mkdir(parents=True, exist_ok=True)
    for name, data in files:
        path = destination / name
        temp = path.with_suffix(".txt.tmp")
        temp.write_bytes(data)
        temp.replace(path)
    return len(files)

def gui():
    import tkinter as tk
    from tkinter import filedialog, messagebox
    root = tk.Tk()
    root.withdraw()
    try:
        source = filedialog.askdirectory(title="編集用DBのフォルダーを選択")
        if not source:
            return
        dest = filedialog.askdirectory(title="高速DBの出力先フォルダーを選択")
        if not dest:
            return
        count = convert(source, dest)
        messagebox.showinfo("完了", f"{count} 個の高速検索用txtを作成しました。")
    except Exception as exc:
        messagebox.showerror("DB変換エラー", str(exc))
    finally:
        root.destroy()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", nargs="?")
    parser.add_argument("destination", nargs="?")
    args = parser.parse_args()
    if not args.source and not args.destination:
        gui()
    elif args.source and args.destination:
        print(f"Converted {convert(args.source, args.destination)} databases")
    else:
        parser.error("Provide both source and destination folders")

if __name__ == "__main__":
    main()
