"""Read-only evidence for SD operations without firmware SD result records.

ROM CRCs are computed by the existing reader from the physical SD file.
A save end message alone is NOT sufficient: list its new SD directory and
require one payload of the exact advertised size before approving the save.
"""
import re


class SdConsoleEvidence:
    ROM_TARGETS = frozenset(("NES", "PCE_SWAP", "PCE_RAW", "WS"))
    SAVE_TARGETS = frozenset(("GB", "NES", "WS"))
    ROM_EXTENSIONS = {
        "NES": (".nes",), "PCE": (".pce",), "WS": (".ws", ".wsc"),
    }
    SAVE_EXTENSIONS = {"GB": (".sav",), "NES": (".sav",), "WS": (".save", ".eep")}
    # These are actual firmware error/prompt strings, not arbitrary substrings
    # of database titles. Existing structured SD result handling is retained.
    STOP_LINES = frozenset((
        "Invalid Checksum", "Checksum Error", "GAMEPAK ERROR",
        "Cartridge unknown", "Database missing", "Can't create file",
        "Can't open file", "ROM SIZE 0K", "RAM SIZE 0K",
        "No save for this game", "No save or unsupported type", "Unknown save type",
        "RAM FILE FAILED!", "SD CRC32 read incomplete", "SD CRC32 SPI restore failed",
        "SD CRC32 seek failed", "SD CRC32 invalid position", "File not found",
        "Cart has no SRAM", "Savetype Error", "did not verify",
        "-> Not found", "-> Error",
    ))

    def __init__(self, target):
        self.target = target
        self.system = "PCE" if target.startswith("PCE_") else target
        self.nes_settings = {}
        self.start(None)

    def start(self, kind):
        self.kind = kind
        self.structured = False
        self.path = None
        self.crc = None
        self.crc_pending = False
        self.pce_detected_size = None
        self.rom_verified = False
        self.save_end = False
        self.nes_save_dumped = False
        self.list_requested = False
        self.list_started = False
        self.list_verified = False
        self.list_sizes = []
        self.expected_size = None

    def handles(self, kind):
        return (kind == self.kind and
                ((kind == "ROM" and self.target in self.ROM_TARGETS) or
                 (kind == "SAVE" and self.target in self.SAVE_TARGETS)))

    def feed_nes_settings(self, line):
        match = re.fullmatch(r"(MAPPER|PRG SIZE|CHR SIZE|RAM SIZE):\s*(\d+)\s*([KB]?)",
                             line.strip(), re.I)
        if not match:
            return
        key, count, unit = match.groups()
        key, unit, count = key.upper(), unit.upper(), int(count)
        if key == "MAPPER":
            valid = not unit and count <= 4095
        elif key == "RAM SIZE":
            valid = unit in ("K", "B") and count <= 1024 * 1024
        else:
            valid = unit == "K" and count <= 65536 and (key != "PRG SIZE" or count > 0)
        self.nes_settings[key] = count if valid else None
        if key == "RAM SIZE" and valid and unit == "K":
            self.nes_settings[key] *= 1024

    @property
    def nes_ready(self):
        return all(self.nes_settings.get(key) is not None
                   for key in ("MAPPER", "PRG SIZE", "CHR SIZE", "RAM SIZE"))

    @staticmethod
    def stop_reason(line):
        stripped = line.strip()
        if (line in SdConsoleEvidence.STOP_LINES or
                stripped in SdConsoleEvidence.STOP_LINES or
                re.fullmatch(r"Checksum:\s*[0-9A-F]+\s*!=\s*[0-9A-F]+", stripped, re.I) or
                stripped.startswith(("[Auto] stopped;", "Can't open file", "Can't create file"))):
            return f"SD読み取り異常: {stripped}"
        return None

    def _path(self, line):
        # The reader prints the folder followed by "..." or "/". The
        # folder counter is mandatory; never accept a path from a DB title.
        match = re.fullmatch(r"(Saving to|Saved to)\s+/?([^/]+)/(ROM|SAVE)/(.+)/(\d+)(?:/\.\.\.|\.\.\.|/)?",
                             line)
        if not match:
            return "SD保存先の表示が不正です"
        verb, system, kind, name, number = match.groups()
        path = f"/{system}/{kind}/{name}/{number}"
        if (system != self.system or kind != self.kind or
                any(part in ("", ".", "..") for part in path[1:].split("/")) or
                any(ch in path for ch in ("\0", "\t", "\r", "\n", "\\", ":")) or
                "\ufffd" in path):
            return "SD保存先が想定外です"
        if self.path is not None and path != self.path:
            return "SD保存先が途中で変更されました"
        self.path = path
        if verb == "Saved to" and kind == "SAVE" and system == "GB":
            self.save_end = True
        return None

    def _rom_tail(self, tail):
        tail = tail.strip()
        if not tail:
            return None
        db = re.fullmatch(r"\[PC DB\] ([^:]+): (found|not found)(.*)", tail, re.I)
        if db:
            name, status, tail = db.groups()
            if name.casefold() != self.system.lower() + ".txt" or status.lower() != "found":
                return "ROMのCRCが対象DBに一致しません"
            tail = tail.strip()
            if not tail:
                return None
        if tail.startswith("-> "):
            title = tail[3:].strip()
            if (title.casefold() in ("error", "not found") or
                    not title.lower().endswith(self.ROM_EXTENSIONS[self.system])):
                return "ROMのDB照合完了を確認できません"
            if self.system == "PCE" and self.pce_detected_size is None:
                return "PCEの自動検出ROMサイズを確認できません"
            self.rom_verified = True
            return None
        return "ROMのCRC32照合表示が想定外です"

    def feed(self, line, expected_size=None):
        """Consume only the active operation's real reader console lines."""
        if not self.handles(self.kind) or self.structured:
            return None
        line = line.strip()
        if line.startswith(("Saving to ", "Saved to ")):
            return self._path(line)
        if self.kind == "ROM":
            if self.system == "PCE":
                if line.startswith("Forced size:"):
                    return "PCE ROMサイズの手動指定を検出しました"
                if line.startswith("Detected size:"):
                    size = re.fullmatch(r"Detected size:\s*(16|32|128|256|384|512|768|1024|2560)\s*KB", line, re.I)
                    if not size:
                        return "PCEのROMサイズ検出結果が不正です"
                    self.pce_detected_size = int(size[1]) * 1024
            if line.startswith("CRC32..."):
                if not self.path or self.crc is not None or self.crc_pending:
                    return "ROMのCRC32表示が不正です"
                tail = line[len("CRC32..."):].strip()
                # Verbose builds print a physical-read profile between the
                # CRC32 caption and the hex value. Never mistake it for CRC.
                if not tail or tail.startswith("[SD CRC32 profile]"):
                    if tail and not (" complete=1 " in tail and " restored=1 " in tail):
                        return "SD CRC32読み戻し失敗"
                    self.crc_pending = True
                    return None
                match = re.fullmatch(r"([0-9A-F]{8})(.*)", tail, re.I)
                if not match:
                    return "ROMのCRC32表示が不正です"
                self.crc = match[1].upper()
                return self._rom_tail(match[2])
            if self.crc_pending:
                if line.startswith("[SD CRC32 profile]"):
                    if not (" complete=1 " in line and " restored=1 " in line):
                        return "SD CRC32読み戻し失敗"
                    return None
                if not line or line.startswith(("[SD CRC32 alignment]", "[LED]", "[LED Activity]")):
                    return None
                match = re.fullmatch(r"([0-9A-F]{8})(.*)", line, re.I)
                if match:
                    self.crc = match[1].upper()
                    self.crc_pending = False
                    return self._rom_tail(match[2])
            if self.crc is not None and line.startswith(("[PC DB]", "-> ")):
                return self._rom_tail(line)
        elif self.kind == "SAVE":
            if self.system == "NES":
                if line == "RAM FILE DUMPED!":
                    if not self.path:
                        return "NESセーブの保存先が確認できません"
                    self.nes_save_dumped = True
                elif line.startswith("CRC:"):
                    if (not self.nes_save_dumped or
                            not re.fullmatch(r"CRC:\s*[0-9A-F]{8}", line, re.I)):
                        return "NESセーブのCRC読み戻しが確認できません"
                    self.save_end = True
            elif self.path and (line == "Done" or
                    (self.system == "GB" and expected_size == 0x108000 and line in ("OK", "-> OK"))):
                self.save_end = True
        return None

    def request_list(self, expected_size):
        if (not self.save_end or not self.path or self.list_requested or
                not isinstance(expected_size, int) or expected_size <= 0):
            return None
        self.expected_size = expected_size
        self.list_requested = True
        return self.path

    def feed_list(self, line):
        if not self.list_requested:
            return None
        if line.startswith("[SD Browser] list begin\t"):
            if self.list_started or line.partition("\t")[2] != self.path:
                return "SDセーブ確認先が一致しません"
            self.list_started = True
        elif line.startswith("[SD Entry]\t"):
            fields = line.split("\t")
            if (not self.list_started or len(fields) != 4 or fields[1] not in ("F", "D")
                    or not fields[3].isdigit()):
                return "SDセーブ一覧の応答が不正です"
            _, kind, name, size = fields
            if kind == "F" and name.lower().endswith(self.SAVE_EXTENSIONS[self.system]):
                self.list_sizes.append(int(size))
        elif line.startswith("[SD Browser] list complete\t"):
            if not self.list_started or line.partition("\t")[2] != self.path:
                return "SDセーブ一覧の終了通知が一致しません"
            if self.list_sizes != [self.expected_size]:
                return f"SDセーブのファイル数・サイズが不一致: {self.list_sizes} (想定 {self.expected_size} bytes)"
            self.list_verified = True
        elif line.startswith("[SD Browser]") or line == "[Reader] input ready":
            return "SDセーブのファイル確認が完了しませんでした"
        return None
