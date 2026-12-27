"""PC-side virtual SD, confined to the user-selected output directory."""
import calendar
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import queue
import re
import struct
import time
import zlib
from ram_status import decode_ram
from sd_dump_timer import SdDumpTimer, format_sd_transfer
from browser_request import TOKEN, response as browser_response
from transfer_timing import begin_2m, finish_2m, elapsed_transfer
from indexed_db_host import open_database_body, lookup_rom_title, expected_rom_crc, INDEXED_NAMES

ROM_DATABASES = {
    ".a52": ("5200.txt",),
    ".col": ("colv.txt",),
    ".u2": ("cps3.txt",),
    ".gb": ("gb.txt",), ".gbc": ("gb.txt",), ".gba": ("gba.txt",),
    ".int": ("intv.txt",), ".j64": ("jag.txt",), ".lnx": ("lynx.txt",),
    ".bin": ("md.txt", "32x.txt"), ".md": ("md.txt",), ".gen": ("md.txt",),
    ".z64": ("n64.txt",), ".n64": ("n64.txt",), ".v64": ("n64.txt",),
    ".nes": ("nes.txt",), ".min": ("pkmn.txt",), ".pcw": ("pcw.txt",),
    ".pce": ("pce.txt",), ".sms": ("sms.txt",), ".gg": ("gg.txt",),
    ".sg": ("sg1000.txt",), ".sfc": ("snes.txt",), ".smc": ("snes.txt",),
    ".st": ("st.txt",), ".vb": ("vb.txt",), ".ws": ("ws.txt",),
    ".wsc": ("ws.txt",), ".sv": ("wsv.txt",),
}


class Storage:
    def __init__(self, root, log=print, keys=None, preferred_baud=250000,
                 dump_baud=250000, cancel_event=None, progress=None,
                 host_state=None, transfer_block=512, checkpoint_kib=16):
        self.root = Path(root).resolve()
        self.root.mkdir(parents=True, exist_ok=True)
        self.cwd = self.root
        self.handles = {}
        self._dump_dir = None
        self._dump_stat = None
        self._cart_lookup = None
        self._dump_failed = False
        self.log = log
        self.keys = keys if keys is not None else queue.Queue()
        self.manifest = {}
        self.hello = False
        self.pending_input = bytearray()
        self.input_backlog = bytearray()
        self.preferred_baud = preferred_baud
        self.dump_baud = dump_baud
        self.transfer_block = transfer_block if transfer_block in (512, 1024) else 512
        self.checkpoint_kib = checkpoint_kib if checkpoint_kib in (16, 32) else 16
        self.cancel_event = cancel_event
        self.progress = progress
        self.console_text = ""
        self.last_verification = ""
        self.last_rom_path = None
        self.host_state = host_state if host_state is not None else {}
        self.console_pending = ""
        self.sd_dump_timer = SdDumpTimer()
        self.companion_boot = ""
        self.companion_devices = []
        self.companion_card = {}
        self.companion_identifying = False
        self.companion_search = False
        self.companion_title = ""
        self.companion_dump = None

    @staticmethod
    def _companion_log_line(line):
        """Keep user-facing dump information; drop transport/UI telemetry."""
        stripped = line.lstrip("\r")
        internal = (
            "[LED]", "[LED Activity]", "[Control]", "[Benchmark]",
            "[Baud]", "[Storage Mode]", "[SD Browser]", "[SD Entry]",
            "[Timing us]", "[Checkpoint active]", "[TX buffer]", "[TX test]", "[Prefetch]",
            "[Cache]", "[Memory]", "[RAM]", "[Browser protocol]",
            "[SD Progress]", "[Reader]", "[Input]",
        )
        return not stripped.startswith(internal)

    def append_console_log(self, text):
        metrics = []
        self.console_pending += text.replace("\r", "\n")
        while "\n" in self.console_pending:
            line, self.console_pending = self.console_pending.split("\n", 1)
            if line.startswith("[DUMPFAIL]\t") and self._dump_dir is not None:
                # Reader-side checks (e.g. MD and WS) may finish after close.
                # Never use a console string as a filesystem path.
                if line == "[DUMPFAIL]\t" + self._dump_dir.relative_to(self.root).as_posix():
                    self._dump_failed = True
                    self._mark_failed_dump()
            complete = line + "\n"
            self._remember_companion_line(line)
            summary = format_sd_transfer(line)
            if summary is not None:
                metrics.append(summary)
            if self._companion_log_line(complete):
                self.console_text = (self.console_text + complete)[-65536:]
        return metrics

    def path(self, raw):
        name = raw.decode("utf-8", errors="strict")
        if "\\" in name or ":" in name or "\x00" in name:
            raise ValueError("invalid path")
        relative = PurePosixPath(name)
        base = self.root if relative.is_absolute() else self.cwd
        target = base.joinpath(*[p for p in relative.parts if p != "/"]).resolve()
        if not target.is_relative_to(self.root):
            raise ValueError("path outside session")
        # Avoid Windows device/alternate-stream aliases and metadata collisions.
        for part in target.relative_to(self.root).parts:
            if part.endswith((".", " ")) or part.lower() in {".pc-manifest.json", ".pc-manifest.tmp", ".pc-session"}:
                raise ValueError("reserved path")
            stem = part.split(".")[0].upper()
            if stem in {"CON", "PRN", "AUX", "NUL"} or stem in {f"{s}{i}" for s in ("COM", "LPT") for i in range(1, 10)}:
                raise ValueError("reserved device")
        return target

    def _make_directory(self, path):
        self._dump_dir = None
        self._dump_failed = False
        try:
            path.mkdir(parents=True)
        except FileExistsError:
            if not path.is_dir():
                raise
            return  # Existing directories are never ours to rename.
        parts = path.relative_to(self.root).parts
        if (len(parts) >= 3 and re.fullmatch(r"[0-9]+", path.name)
                and parts[1] in ("ROM", "SAVE", "RAM", "FL", "SIMM", "Cartridge", "UM6650")):
            self._dump_stat = path.stat()
            self._dump_dir = path

    def _mark_failed_dump(self):
        """Best effort only. Never turn a directory-label error into a USB error."""
        old = self._dump_dir
        if old is None or not self._dump_failed:
            return
        if any(e["path"].is_relative_to(old) for e in self.handles.values()):
            return  # Defer until the last open file is closed.
        self._dump_dir = None
        self._dump_failed = False
        new = old.with_name(old.name + "_DUMPFAIL")
        prefix = old.relative_to(self.root).as_posix() + "/"
        updated = new.relative_to(self.root).as_posix() + "/"
        try:
            names = [key for key in self.manifest if key.startswith(prefix)]
            if not any(not key.lower().endswith(".txt") for key in names):
                return
            if old.resolve() != old or not old.is_dir() or not os.path.samestat(old.stat(), self._dump_stat):
                raise OSError("dump directory changed")
            files = list(old.iterdir())
            if not files or any(prefix + child.name not in names or not child.is_file() for child in files):
                raise OSError("unrelated files in dump directory")
            if os.path.lexists(new):
                raise FileExistsError(new)
            old.rename(new)
        except OSError as exc:
            self.log(f"[DUMPFAIL] cannot rename {prefix} ({exc})\n")
            return
        if self.cwd.is_relative_to(old):
            self.cwd = new / self.cwd.relative_to(old)
        if self.last_rom_path is not None and self.last_rom_path.is_relative_to(old):
            self.last_rom_path = new / self.last_rom_path.relative_to(old)
        for key in names:
            self.manifest[updated + key[len(prefix):]] = self.manifest.pop(key)
        self.log(f"[DUMPFAIL] {prefix} -> {updated}\n")
        try:
            self.record()
        except OSError as exc:
            self.log(f"[DUMPFAIL] manifest update failed ({exc})\n")

    def record(self):
        tmp = self.root / ".pc-manifest.tmp"
        tmp.write_text(json.dumps(self.manifest, indent=2, ensure_ascii=False), encoding="utf-8")
        tmp.replace(self.root / ".pc-manifest.json")

    @staticmethod
    def _snes_header(data):
        """Return (stored checksum, chip byte) from the most plausible SNES header."""
        candidates = []
        for start in (0x7FB0, 0xFFB0, 0x40FFB0):
            if start + 0x30 > len(data):
                continue
            complement = int.from_bytes(data[start + 0x2C:start + 0x2E], "little")
            checksum = int.from_bytes(data[start + 0x2E:start + 0x30], "little")
            map_mode = data[start + 0x25] & 0x0F
            score = 2 if ((complement + checksum) & 0xFFFF) == 0xFFFF else 0
            score += 1 if map_mode in (0, 1, 2, 3, 5, 10) else 0
            candidates.append((score, checksum, data[start + 0x26]))
        return max(candidates, default=(0, None, None), key=lambda item: item[0])[1:]

    @staticmethod
    def _snes_checksum(data, chips=None):
        """Match the firmware's mirrored-ROM checksum rules, without USB rereads."""
        size = len(data)
        mbit = size * 8 // 1024 // 1024
        total = sum(data)
        if mbit in (10, 12, 20, 24):
            base = 2 * 1024 * 1024 if mbit > 16 else 1024 * 1024
            mirror = size - base
            if mbit == 24 and chips == 245:
                total *= 2
            elif mirror > 0:
                total = sum(data[:base]) + (base // mirror) * sum(data[base:])
        elif mbit == 40 and chips == 85:
            total = sum(data[:4 * 1024 * 1024]) + 4 * sum(data[4 * 1024 * 1024:])
        elif mbit == 48:
            total = sum(data[:4 * 1024 * 1024]) + 2 * sum(data[4 * 1024 * 1024:])
        return total & 0xFFFF

    @staticmethod
    def _gba_header_checksum(header):
        """Match checksumHeader_GBA; byte BD stores the expected checksum."""
        if len(header) < 0xBE:
            return None
        return header[0xBD], (-sum(header[0xA0:0xBD]) - 0x19) & 0xFF

    def verify_rom(self, path):
        """Verify a completed ROM and search its database entirely on the PC."""
        suffix = path.suffix.lower()
        # Raw NES PRG/CHR has no iNES header and must keep its .bin extension.
        raw_nes = suffix == ".bin" and path.relative_to(self.root).parts[:2] == ("NES", "ROM")
        database_names = ("nes.txt",) if raw_nes else ROM_DATABASES.get(suffix)
        if not database_names:
            return 0
        crc = 0
        gba_header = bytearray() if suffix == ".gba" else None
        rom_data = bytearray() if suffix in (".sfc", ".smc") else None
        offset = 16 if suffix == ".nes" else (64 if suffix == ".lnx" else 0)
        with path.open("rb") as source:
            if offset:
                source.seek(offset)
            for block in iter(lambda: source.read(1024 * 1024), b""):
                crc = zlib.crc32(block, crc)
                if gba_header is not None and len(gba_header) < 0xBE:
                    gba_header.extend(block[:0xBE - len(gba_header)])
                if rom_data is not None:
                    rom_data.extend(block)
        crc_text = f"{crc & 0xffffffff:08X}"
        match = expected = None
        for database_name in database_names:
            database = self.root / database_name
            if not database.is_file():
                continue
            try:
                match = lookup_rom_title(database, crc_text)
                if (not match and self._cart_lookup and self.companion_dump is not None
                        and self._cart_lookup[0] == database and path.parent == self._dump_dir):
                    expected = expected_rom_crc(database, self._cart_lookup[1], self.companion_title)
            except (OSError, ValueError) as exc:
                self.log(f"[PC DB] {database.name}: {exc}\n")
                continue
            if match:
                break
        result = f"[VERIFY] CRC32={crc_text}"
        checksum_ok = True
        gba_status = None
        if gba_header is not None:
            header_check = self._gba_header_checksum(gba_header)
            if header_check is None:
                checksum_ok = False
                gba_status = "Checksum: unavailable -> ERROR (GBA header too short)"
            else:
                stored, calculated = header_check
                checksum_ok = calculated == stored
                gba_status = (f"Checksum: {calculated:02X} -> OK" if checksum_ok else
                              f"Checksum: {calculated:02X} != {stored:02X} -> MISMATCH (GBA header)")
        if rom_data is not None:
            stored, chips = self._snes_header(rom_data)
            calculated = self._snes_checksum(rom_data, chips)
            if stored is None:
                result += f"  SNES-CHECKSUM={calculated:04X} (header not found)"
            else:
                checksum_ok = calculated == stored
                state = "OK" if calculated == stored else f"MISMATCH header={stored:04X}"
                result += f"  SNES-CHECKSUM={calculated:04X} {state}"
        # Only a known expected CRC is evidence here. A full DB hit (e.g.
        # another revision) takes precedence over an initial candidate.
        if not match and expected and expected != crc_text:
            checksum_ok = False
            result += f"  CRC32-MISMATCH expected={expected}"
        # PCE verification below uses the DB alone. A missing DB entry
        # still stops Auto but is not evidence of an internal checksum error.
        if not checksum_ok and path.parent == self._dump_dir:
            self._dump_failed = True
        if suffix == ".pce":
            checksum_ok = bool(match)
            result += "  PCE-CHECK=OK" if match else "  PCE-CHECK=MISMATCH"
        result += f"  DB={match}" if match else "  DB=no match"
        if match and not raw_nes:
            safe_name = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", Path(match).name).rstrip(". ")
            # Match the original firmware: a CRC database hit supplies the
            # complete canonical filename, including its extension.
            if safe_name:
                renamed = path.with_name(safe_name)
                if renamed != path:
                    if renamed.exists():
                        result += "  RENAME=skipped (target exists)"
                    else:
                        old_name = path.relative_to(self.root).as_posix()
                        path.rename(renamed)
                        new_name = renamed.relative_to(self.root).as_posix()
                        self.manifest[new_name] = self.manifest.pop(old_name)
                        self.record()
                        result += f"  RENAMED={new_name}"
                        path = renamed
        if gba_status is not None:
            result += "\n" + gba_status
        self.last_verification = result
        self.last_rom_path = path
        self.log(result + "\n")
        return 1 if match and checksum_ok else 3

    def verify_msx(self, path):
        """Name an MSX dump from its selected database title and record CRC32."""
        crc = 0
        with path.open("rb") as source:
            for block in iter(lambda: source.read(1024 * 1024), b""):
                crc = zlib.crc32(block, crc)
        result = f"[VERIFY] CRC32={crc & 0xffffffff:08X}  DB=not installed"
        title = self.host_state.pop("msx_title", "")
        if title:
            safe_name = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "_", title).rstrip(". ")
            if safe_name:
                renamed = path.with_name(safe_name + path.suffix.lower())
                if renamed != path and not renamed.exists():
                    old_name = path.relative_to(self.root).as_posix()
                    path.rename(renamed)
                    new_name = renamed.relative_to(self.root).as_posix()
                    self.manifest[new_name] = self.manifest.pop(old_name)
                    self.record()
                    result += f"  SELECTED={title}  RENAMED={new_name}"
                    path = renamed
                elif renamed.exists() and renamed != path:
                    result += "  RENAME=skipped (target exists)"
        self.last_verification = result
        self.last_rom_path = path
        self.log(result + "\n")
        return 2

    def _remember_companion_line(self, raw):
        """Keep bounded card metadata separate from one ROM operation."""
        line = raw.strip()
        if not line:
            return
        if re.match(r"^OSCR\s+HW\d+\s+V", line):
            self._cart_lookup = None
            self.companion_boot = line[:256]
            self.companion_devices = []
            self.companion_card.clear()
            self.companion_title = ""
            self.companion_search = False
            self.companion_identifying = False
            self.companion_dump = None
            return
        if line.startswith("[+] "):
            action = line[4:].strip()
            self.companion_dump = None
            if action in ("Read ROM", "Read Cart", "Read iNES Rom", "Read PRG/CHR"):
                self.companion_dump = {"action": line, "saving": "", "stars": 0,
                                       "started": time.strftime("%Y-%m-%d %H:%M:%S")}
                self.companion_identifying = False
            elif re.match(r"^(Read|Write|Force|Test|Refresh|Change|Select|Flash|Erase|Reset)\b", action):
                if action.startswith(("Change", "Force", "Refresh", "Select", "Reset")):
                    self._cart_lookup = None
                if action in ("Refresh Cart", "Select Cart", "Reset"):
                    self.companion_card.clear()
                    self.companion_title = ""
                    self.companion_search = False
                    self.companion_identifying = True
            else:
                self._cart_lookup = None
                primary = {"Game Boy", "NES/Famicom", "Super Nintendo/SFC",
                           "Nintendo 64 (3V)", "Mega Drive/Genesis",
                           "SMS/GG/MIII/SG-1000", "PC Engine/TG16", "MSX"}
                if action in primary:
                    self.companion_devices = [line]
                else:
                    self.companion_devices = self.companion_devices[:1] + [line]
                self.companion_card.clear()
                self.companion_title = ""
                self.companion_search = False
                self.companion_identifying = True
            return
        if line in ("Searching database", "Searching database..."):
            self._cart_lookup = None
        if line == "Searching database...":
            self.companion_card.clear()
            self.companion_title = ""
            self.companion_search = True
            self.companion_identifying = True
            self.companion_dump = None
            return
        field = re.match(
            r"^(Name|PcConsole|Serial|Revision|ROM Size|Save Size|Save Type|Save Lib|"
            r"Header Checksum|Type|ICs|Mapper|MAPPER|PRG SIZE|CHR SIZE|RAM SIZE|"
            r"Checksum|ChkS|Sram|bramCheck|Header CRC32):\s*(.*)$", line)
        if field and self.companion_dump is None:
            key, value = field.groups()
            identity = key in ("Name", "Serial", "PcConsole")
            if identity and not self.companion_identifying and (
                    key == "Name" or self.companion_card.get(key) != line):
                self.companion_card.clear()
                self.companion_title = ""
                self.companion_search = False
                self.companion_identifying = True
            self.companion_card[key] = line[:1024]
            return
        if self.companion_identifying and re.search(
                r"\.(?:gba|gbc?|sfc|smc|z64|n64|v64|md|bin|nes|pce|sms|gg|rom)$", line, re.I):
            self.companion_title = line[:1024]
            return
        if self.companion_dump is not None:
            if line.startswith("Saving to "):
                self.companion_dump["saving"] = line[:4096]
            elif re.fullmatch(r"\[*\*+\]?", line):
                self.companion_dump["stars"] = min(
                    80, self.companion_dump["stars"] + line.count("*"))

    def _format_companion_log(self, verification):
        """Format only cached card details and the current ROM operation."""
        result = []

        def add_group(*lines):
            lines = [line for line in lines if line]
            if not lines:
                return
            if result:
                result.append("")
            result.extend(lines)

        add_group(self.companion_boot)
        if self.companion_dump is not None:
            for device in self.companion_devices:
                add_group(device)
            if self.companion_search:
                add_group("Searching database...")
            card_lines = list(self.companion_card.values())
            name_index = next(
                (i for i, line in enumerate(card_lines) if line.startswith("Name:")),
                len(card_lines),
            )
            add_group(self.companion_title, *card_lines[:name_index])
            add_group(*card_lines[name_index:])
            add_group(self.companion_dump["action"])
            progress = (
                "[" + "*" * self.companion_dump["stars"] + "]"
                if self.companion_dump["stars"] else ""
            )
            add_group(self.companion_dump["saving"], progress)
            if self.companion_dump.get("started"):
                add_group("Dump started: " + self.companion_dump["started"],
                          "Dump finished: " + time.strftime("%Y-%m-%d %H:%M:%S"))

        verify_lines = [line.strip() for line in verification.splitlines() if line.strip()]
        details = [line for line in verify_lines if line.startswith("Checksum:")]
        for line in verify_lines:
            if line.startswith("Checksum:"):
                continue
            match = re.match(r"^\[VERIFY\]\s+CRC32=([0-9A-Fa-f]{8})(.*)$", line)
            if not match:
                details.append(line)
                continue
            fields = [field.strip() for field in match.group(2).split("  ") if field.strip()]
            db = next((field[3:] for field in fields if field.startswith("DB=")), None)
            crc_line = "CRC32... " + match.group(1).upper()
            details.append(crc_line + (" -> " + db if db is not None else ""))
            details.extend(field for field in fields if not field.startswith("DB="))
        add_group(*details)
        return "\n".join(result).rstrip() + "\n"

    def write_companion_log(self, rom_path):
        """Create the dump TXT on the PC without a second reader-side stream."""
        path = self.last_rom_path if self.last_rom_path is not None else rom_path
        companion = path.with_suffix(".txt")
        if self.console_pending:
            self._remember_companion_line(self.console_pending)
            if self._companion_log_line(self.console_pending):
                self.console_text = (self.console_text + self.console_pending)[-65536:]
        self.console_pending = ""
        body = self._format_companion_log(self.last_verification)
        companion.write_text(body, encoding="utf-8")
        digest = hashlib.sha256(companion.read_bytes()).hexdigest()
        name = companion.relative_to(self.root).as_posix()
        self.manifest[name] = {"state": "closed", "bytes": companion.stat().st_size, "sha256": digest}
        self.record()
        self.log(f"\n[SAVED] {name} ({companion.stat().st_size} bytes) SHA256={digest}\n")
        self.console_text = ""
        self.companion_dump = None

    def allocate(self, path, flags=1):
        path = path.resolve()
        if not path.is_relative_to(self.root):
            raise ValueError("directory entry outside session")
        if len(self.handles) >= 16:
            raise OSError("too many open files")
        write = bool(flags & 2)
        if path.is_dir():
            if write:
                raise IsADirectoryError(path)
            entry = {"path": path, "file": None, "entries": sorted(path.iterdir()), "index": 0, "write": False}
        else:
            if flags & 8 and not write:
                raise ValueError("truncate requires write")
            if not path.exists() and not (flags & 4 and write):
                raise FileNotFoundError(path)
            mode = "w+b" if write and (flags & 8 or not path.exists()) else ("r+b" if write else "rb")
            if not write and path.parent == self.root and path.name.casefold() in INDEXED_NAMES:
                f, logical_size, indexed = open_database_body(path)
            else:
                f = path.open(mode)
                logical_size = path.stat().st_size
                indexed = False
            entry = {"path": path, "file": f, "write": write, "indexed_db": indexed,
                     "transfer_start": None, "transfer_bytes": 0,
                     "transfer_last_time": None, "transfer_last_bytes": 0}
            if write:
                name = path.relative_to(self.root).as_posix()
                self.manifest[name] = {"state": "incomplete"}
                try:
                    self.record()
                except Exception:
                    f.close()
                    if path.parent == self._dump_dir:
                        self._dump_failed = True
                        self._mark_failed_dump()
                    raise
        handle = next(i for i in range(1, 256) if i not in self.handles)
        self.handles[handle] = entry
        size = logical_size if entry["file"] else 0
        if size > 0xffffffff:
            self.close_handle(handle)
            raise ValueError("file too large")
        kind = (0 if entry["file"] else 1) | (2 if path.name.startswith(".") else 0)
        return bytes((handle, kind)) + struct.pack("<I", size)

    def close_handle(self, handle, complete=True):
        entry = self.handles[handle]
        path = entry["path"]
        n64_trace = entry["write"] and path.suffix.lower() in (".z64", ".n64", ".v64")
        close_started = time.perf_counter()
        complete = complete and not entry.get("cancelled", False)

        def trace_close(phase):
            if n64_trace:
                elapsed = time.perf_counter() - close_started
                self.log(f"[N64 close] {phase} after {elapsed:.3f} s; finalize={complete}\n")

        trace_close(f"begin handle={handle} path={path.name}")
        f = entry["file"]
        dump_write = entry["write"] and path.parent == self._dump_dir
        if dump_write and not complete and not entry.get("cancelled"):
            self._dump_failed = True
        if f and not f.closed:
            if entry["write"]:
                f.flush()
                if dump_write and complete and not os.fstat(f.fileno()).st_size:
                    self._dump_failed = True
                trace_close("file flush complete")
                os.fsync(f.fileno())
                trace_close("file fsync complete")
            f.close()
            trace_close("file handle closed")
        if entry["write"] and complete:
            path = entry["path"]
            if path.relative_to(self.root).as_posix() == "__diagnostics__/tx-test.crpctest":
                self.validate_transmit_test(path)
            if entry["transfer_start"] is not None:
                elapsed = elapsed_transfer(entry, time.monotonic())
                average = entry["transfer_bytes"] / elapsed / 1024
                self.log(f"[Transfer complete]\t{entry['transfer_bytes']}\t{elapsed:.3f}\t{average:.1f}\n")
            if path.relative_to(self.root).as_posix() == "__diagnostics__/tx-test.crpctest":
                path.unlink()
                self.manifest.pop("__diagnostics__/tx-test.crpctest", None)
                self.record()
                del self.handles[handle]
                self.log("[TX test] successful diagnostic data removed\n")
                return 0
            with path.open("rb") as source:
                digest = hashlib.file_digest(source, "sha256").hexdigest()
            trace_close("SHA-256 complete")
            name = path.relative_to(self.root).as_posix()
            self.manifest[name] = {"state": "closed", "bytes": path.stat().st_size, "sha256": digest}
            self.record()
            trace_close("manifest marked closed")
            self.log(f"\n[SAVED] {name} ({path.stat().st_size} bytes) SHA256={digest}\n")
            relative_parts = path.relative_to(self.root).parts
            is_msx_rom = (relative_parts and relative_parts[0].upper() == "MSX" and
                          path.suffix.lower() == ".bin")
            trace_close("ROM database verification begin")
            verify_code = self.verify_msx(path) if is_msx_rom else self.verify_rom(path)
            trace_close("ROM database verification complete")
            if path.suffix.lower() in ROM_DATABASES or is_msx_rom:
                self.write_companion_log(path)
                trace_close("companion log complete")
        else:
            trace_close("file left incomplete")
            verify_code = 0
            if entry.get("cancelled", False) and entry["write"]:
                path = entry["path"]
                name = path.relative_to(self.root).as_posix()
                path.unlink(missing_ok=True)
                self.manifest.pop(name, None)
                self.record()
                self.log(f"[CANCELLED] removed incomplete file: {name}\n")
        del self.handles[handle]
        self._mark_failed_dump()
        return verify_code

    def validate_transmit_test(self, path):
        """Validate outside the timed transfer, before marking the file closed."""
        if path.stat().st_size != 1048576:
            raise ValueError("TX test size mismatch")
        pattern = bytes(range(256)) * 2
        with path.open("rb") as source:
            for offset in range(0, 1048576, 512):
                if source.read(512) != pattern:
                    raise ValueError(f"TX test data mismatch near offset {offset}")
        self.log("[TX test] PASS: size=1048576; all bytes verified\n")

    def begin_2m_transfer(self, handle, started):
        begin_2m(self.handles[handle], started)

    def finish_2m_transfer(self, handle, length, elapsed):
        finish_2m(self.handles[handle], length, elapsed)

    def track_write(self, entry, count):
        now = time.monotonic()
        if entry["transfer_start"] is None:
            entry["transfer_start"] = now
            entry["transfer_last_time"] = now
        entry["transfer_bytes"] += count
        interval = now - entry["transfer_last_time"]
        if interval >= 5.0:
            delta = entry["transfer_bytes"] - entry["transfer_last_bytes"]
            current = delta / interval / 1024
            elapsed = max(now - entry["transfer_start"], 0.001)
            average = entry["transfer_bytes"] / elapsed / 1024
            if self.progress is not None:
                self.progress(entry["transfer_bytes"], current, average)
            entry["transfer_last_time"] = now
            entry["transfer_last_bytes"] = entry["transfer_bytes"]

    def commit_2m_window(self, handle, offset, payload):
        """Host-local write of an already validated mode-33 ROM window."""
        entry = self.handles[handle]
        f = entry["file"]
        if (f is None or not entry["write"] or not 0 <= offset <= 0xffffffff
                or offset % 256 or not 0 < len(payload) <= 262144 or len(payload) % 256):
            raise ValueError("invalid validated 2M window")
        f.seek(offset)
        count = f.write(payload)
        if count != len(payload):
            raise OSError(f"short validated 2M window write: {count}/{len(payload)}")
        self.track_write(entry, count)
        return count

    def dispatch(self, op, p):
        if op == 10 and p and p[0] in self.handles:
            e = self.handles[p[0]]
            if e["file"] is None and e["index"] >= len(e["entries"]):
                return b"\1"  # normal directory EOF
        try:
            return b"\0" + self.execute(op, p)
        except FileNotFoundError as exc:
            if op == 8:  # exists() returning false is normal, not an error log.
                return b"\1"
            self.log(f"\n[ERROR op={op}] {exc}\n")
            return b"\1"
        except (OSError, ValueError, KeyError, UnicodeError, struct.error) as exc:
            self.log(f"\n[ERROR op={op}] {exc}\n")
            return b"\1"

    def execute(self, op, p):
        if op == 1:
            if self.hello or p:
                raise ValueError("reset detected: reconnect to create a fresh session")
            self.hello = True
            self.log("[Connected: CRPC v1 / 250000 baud]\n")
            # Keep checkpoints near 16 KiB for either negotiated frame size.
            checkpoint_blocks = self.checkpoint_kib * 1024 // self.transfer_block
            return struct.pack("<IIBH", self.preferred_baud, self.dump_baud,
                               checkpoint_blocks, self.transfer_block) + b"\x07" + struct.pack("<I", calendar.timegm(time.localtime()) - 946684800)
        if not self.hello:
            raise ValueError("HELLO required")
        if op == 27:
            return browser_response(self.host_state.get("browser_request"), p)
        if op == 26:
            # Out-of-band telemetry: do not add it to ROM companion TXT logs.
            values = decode_ram(p)
            self.log("[RAM]\t" + "\t".join(map(str, values)) + "\n")
            return b""
        if op == 2:
            if not p or p[0] & ~31 or not p[0] & 3:
                raise ValueError("invalid open flags")
            name=p[1:]
            if name==TOKEN:
                request=self.host_state.get("browser_request")
                if not request or request['action']!='C': raise ValueError('no browser copy')
                self._dump_dir = None  # Browser copies are not new cartridge dumps.
                name=request['path'].encode('utf-8')
                target=self.path(name)
                target.parent.mkdir(parents=True,exist_ok=True)
            return self.allocate(self.path(name), p[0])
        if op in (6, 7, 8, 9):
            name=p
            if name==TOKEN:
                request=self.host_state.get("browser_request")
                if not request or request['action']!='C': raise ValueError('no browser copy')
                name=request['path'].encode('utf-8')
            path = self.path(name)
            if op == 6:
                if not path.is_dir():
                    raise NotADirectoryError(path)
                self.cwd = path
            elif op == 7:
                self._make_directory(path)
            elif op == 8:
                if not path.exists():
                    raise FileNotFoundError(path)
            else:
                path.unlink(missing_ok=True)
                self.manifest.pop(path.relative_to(self.root).as_posix(), None)
                self.record()
            return b""
        if op == 13:
            text = p.decode("utf-8", errors="replace")
            elapsed = self.sd_dump_timer.feed(text)
            request=self.host_state.get('browser_request')
            if request:
                text=text.replace(TOKEN.decode(),request['path'])
                for marker in ('[SD Browser] list begin\t/','[SD Browser] list complete\t/'):
                    for ending in ('\r\n','\n'):
                        text=text.replace(marker+ending,marker[:-1]+request['path']+ending)
            metrics = self.append_console_log(text)
            self.log(text)
            for summary in metrics:
                self.log(summary)
            if elapsed is not None:
                self.log(f"[SD dump time] {elapsed:.3f} s (progress interval; host clock)\n")
            return b""
        if op == 14:
            if self.pending_input:
                return bytes(self.pending_input)
            while len(self.input_backlog) < 64:
                try:
                    item = self.keys.get_nowait()
                except queue.Empty:
                    break
                if isinstance(item, int):
                    self.input_backlog.append(item)
                else:
                    self.input_backlog.extend(bytes(item))
            data = self.input_backlog[:64]
            del self.input_backlog[:len(data)]
            self.pending_input = bytearray(data)
            return bytes(data)
        if op == 19:
            if p and self.pending_input[:len(p)] == p:
                del self.pending_input[:len(p)]
                shown = ("<detach>" if p == b"\x04" else
                         p.decode("ascii", errors="replace").replace("\r", "\\r").replace("\n", "\\n"))
                self.log(f"[Input] acknowledged by reader: {shown}\n")
            return b""
        if op in (20, 23) and not self._dump_failed and not any(
                entry["write"] for entry in self.handles.values()):
            self._dump_dir = None
            self._dump_failed = False
        if op == 20:
            self.sd_dump_timer.reset_operation()
            self.log("[Reader] input ready\n")
            return b""
        if op == 23:
            self.sd_dump_timer.reset_operation()
            self.log("[Reader] press button ready\n")
            return b""
        if op == 21:
            if len(p) < 4:
                raise ValueError("invalid database search")
            entry = self.handles[p[0]]
            f = entry["file"]
            if f is None or entry["write"]:
                raise ValueError("database search requires readable file")
            field = p[1]
            keys = [part for part in p[2:].split(b"\0") if part]
            if not keys:
                raise ValueError("database search key missing")
            # Remember identification queries only, never a final CRC search.
            db = entry["path"]
            identity_query = (db.parent == self.root and
                              ((field == 1 and db.name.casefold() in ("nes.txt", "gba.txt", "n64.txt"))
                               or (field == 254 and db.name.casefold() == "snes.txt")))
            if identity_query:
                self._cart_lookup = None
            f.seek(0)
            found = 0xffffffff
            unique = False
            while True:
                record_start = f.tell()
                name = f.readline()
                if not name:
                    break
                data = f.readline().rstrip(b"\r\n")
                f.readline()
                if field == 254:
                    if b",".join(data.split(b",")[1:3]) not in keys:
                        continue
                    if unique:
                        unique = False
                        break
                    found = record_start
                    unique = True
                    continue
                if field == 255:
                    matched = any(key in data for key in keys)
                else:
                    fields = data.split(b",")
                    matched = field < len(fields) and any(fields[field] == key for key in keys)
                if matched:
                    found = record_start
                    break
            self.log(f"[PC DB] {entry['path'].name}: {'found' if found != 0xffffffff else 'not found'}\n")
            if identity_query and found != 0xffffffff and (field != 254 or unique):
                self._cart_lookup = (db, tuple(keys))
            response = struct.pack("<I", found)
            return response + bytes((unique,)) if field == 254 else response
        if op == 18:
            return p
        if op == 24:
            if len(p) != 512:
                raise ValueError("invalid dump-path benchmark length")
            pattern = p[0] ^ 0x5A
            if any(value != ((index ^ pattern ^ 0x5A) & 0xff)
                   for index, value in enumerate(p)):
                raise ValueError("dump-path benchmark data mismatch")
            return b""
        if op == 17:
            if len(p) not in (4, 5) or int.from_bytes(p[:4], "little") not in (250000, 285714, 333333, 400000, 500000, 666667, 1000000, 2000000):
                raise ValueError("unsupported baud")
            if len(p) == 5 and p[4] != 1:
                raise ValueError("invalid baud switch mode")
            return b""
        if not p:
            raise ValueError("missing handle")
        entry = self.handles[p[0]]
        f = entry["file"]
        if op == 3:
            return bytes((self.close_handle(p[0]),))
        elif op == 4:
            if len(p) != 7 or f is None:
                raise ValueError("invalid read")
            offset, count = struct.unpack("<IH", p[1:])
            if count > 512:
                raise ValueError("read too large")
            f.seek(offset)
            return f.read(count)
        elif op in (5, 22):
            if not 5 <= len(p) <= 1029 or not entry["write"]:
                raise ValueError("invalid write")
            offset, = struct.unpack("<I", p[1:5])
            f.seek(offset)
            count = f.write(p[5:])
            if count != len(p) - 5 and entry["path"].parent == self._dump_dir:
                self._dump_failed = True
            self.track_write(entry, count)
            response = struct.pack("<H", count)
            if op == 5:
                cancelled = bool(self.cancel_event and self.cancel_event.is_set())
                if cancelled:
                    self.cancel_event.clear()
                    # PC38 understands the optional cancellation byte.  Keep
                    # ordinary acknowledgements byte-for-byte compatible with
                    # PC37 and older firmware.
                    response += b"\x01"
            return response
        elif op == 25:
            if len(p) != 5 or not entry["write"] or f is None:
                raise ValueError("invalid stream checkpoint")
            expected, = struct.unpack("<I", p[1:5])
            f.flush()
            committed = f.tell()
            if committed != expected:
                raise OSError(f"stream checkpoint mismatch expected={expected} committed={committed}")
            cancelled = bool(self.cancel_event and self.cancel_event.is_set())
            if cancelled:
                self.cancel_event.clear()
                entry["cancelled"] = True
            return struct.pack("<I", committed) + bytes((cancelled,))
        elif op == 10:
            if f is not None:
                raise ValueError("directory required")
            index = entry["index"]
            if index >= len(entry["entries"]):
                raise FileNotFoundError("end of directory")
            entry["index"] += 1
            return self.allocate(entry["entries"][index])
        elif op == 11:
            entry["index"] = 0
        elif op == 15:
            return entry["path"].name.encode("utf-8")[:260]
        elif op == 16:
            if entry.get("indexed_db"):
                raise ValueError("indexed database handle is read-only")
            target = self.path(p[1:])
            if target.exists():
                raise FileExistsError(target)
            previous = entry["path"]
            if f:
                f.flush()
                f.close()
            try:
                previous.rename(target)
            except OSError:
                if f:
                    entry["file"] = previous.open("r+b" if entry["write"] else "rb")
                raise
            entry["path"] = target
            if f:
                entry["file"] = target.open("r+b" if entry["write"] else "rb")
            old = previous.relative_to(self.root).as_posix()
            if old in self.manifest:
                self.manifest[target.relative_to(self.root).as_posix()] = self.manifest.pop(old)
                self.record()
        else:
            raise ValueError("unknown opcode")
        return b""

    def shutdown(self):
        self.sd_dump_timer.reset_operation()
        had_incomplete = any(entry.get("write") for entry in self.handles.values())
        for handle in list(self.handles):
            try:
                self.close_handle(handle, complete=False)
            except OSError as exc:
                self.log(f"[close error] {exc}\n")
                entry = self.handles.pop(handle, None)
                if entry and entry["file"]:
                    try:
                        entry["file"].close()
                    except OSError:
                        pass
        self._mark_failed_dump()
        return had_incomplete
