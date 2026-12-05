"""Presentation-only dump outcome; never drives cartridge or storage operations."""
import re


class DumpResult:
    COLORS = {
        "idle": "white",
        "success": "#86EFAC",
        "failure": "#FCA5A5",
        "save_failure_green": "#86EFAC",
        "save_failure_red": "#FCA5A5",
    }

    def __init__(self):
        self.reset()

    def reset(self):
        self.state = "idle"
        self.active = False
        self.batch = False
        self.saved = False
        self.failed = False
        self.rom_stage = False
        self.rom_failed = False

    def begin_batch(self):
        self.reset()
        self.batch = True

    @property
    def blinking(self):
        return self.state in ("save_failure_green", "save_failure_red")

    def advance_blink(self):
        if self.state == "save_failure_green":
            self.state = "save_failure_red"
        elif self.state == "save_failure_red":
            self.state = "save_failure_green"
        else:
            return False
        return True

    def finish_batch(self, success, save_failure_after_rom=False):
        self.batch = False
        self.active = False
        if save_failure_after_rom and not self.rom_failed:
            self.state = "save_failure_green"
        else:
            self.state = "success" if success and not self.failed else "failure"

    def feed(self, line):
        line = line.strip()
        if line in ("[+] Read ROM", "[+] Read iNES Rom", "[+] Read Cart", "[+] Read Save", "[+] Read SRAM"):
            if not self.batch:
                self.reset()
            else:
                self.rom_stage = line in ("[+] Read ROM", "[+] Read iNES Rom", "[+] Read Cart")
            self.active = True
            self.saved = False
        # A lost connection invalidates any displayed result, including a
        # completed dump whose active flag has already been cleared.
        if line.startswith(("[Disconnected", "[RECONNECT]")):
            self.reset()
            return
        if not (self.active or self.batch):
            return
        if line.startswith("[CANCELLED]") or line == "[SD Browser] copy cancelled":
            if self.batch:
                self.failed = True
                self.state = "failure"
            else:
                self.active = False
                self.state = "idle"
            return
        # Restrict error matching to status fields: filenames and database
        # titles may contain "Error" without indicating a failed read.
        status_text = line
        if line.startswith("[VERIFY]"):
            status_text = re.split(r"\s+DB=", line, maxsplit=1, flags=re.IGNORECASE)[0]
        db_miss = line.startswith("[VERIFY] CRC32=") and line.endswith(" DB=no match")
        if (db_miss or line.startswith(("[ERROR", "Error:", "Fatal error", "SD Error", "Cartridge Error", "GAMEPAK ERROR", "HEADER CHECKSUM ERROR"))
                or (line.startswith(("[VERIFY]", "Checksum:", "Internal checksum", "Checksum", "CRC32"))
                    and re.search(r"MISMATCH|\bError\b|\bERROR\b|\bFAIL(?:ED)?\b", status_text))):
            self.failed = True
            if self.batch and self.rom_stage:
                self.rom_failed = True
            self.state = "failure"
        if line.startswith("[SD result] "):
            result = re.fullmatch(r"\[SD result\] (ROM|SAVE) (OK|FAIL) bytes=(\d+)", line)
            if not result or result.group(2) != "OK" or int(result.group(3)) <= 0:
                self.failed = True
                if self.batch and self.rom_stage:
                    self.rom_failed = True
                self.state = "failure"
            else:
                self.saved = True
                if not self.batch and not self.failed:
                    self.state = "success"
            return
        if line.startswith("[SAVED] "):
            match = re.fullmatch(r"\[SAVED\] (.+) \((\d+) bytes\) SHA256=[0-9a-fA-F]+", line)
            if match and not match[1].lower().endswith(".txt"):
                if int(match[2]) > 0:
                    self.saved = True
                else:
                    self.failed = True
                    self.state = "failure"
        if line.startswith("[VERIFY] CRC32=") or line.startswith("CRC32..."):
            self.saved = True
        if line.startswith(("Checksum:", "Checksum", "Internal checksum")) and re.search(r"\bOK\b", line):
            self.saved = True
        if line == "Press Button..." or line == "[Reader] press button ready":
            if not self.batch:
                if self.failed:
                    self.state = "failure"
                elif self.saved:
                    self.state = "success"
                self.active = False
