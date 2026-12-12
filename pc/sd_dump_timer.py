"""Host-only timing of an existing 20-step SD ROM progress bar."""
import re
import time


class SdDumpTimer:
    ROM_ACTIONS = frozenset(("[+] Read ROM", "[+] Read Cart",
                             "[+] Read iNES Rom", "[+] Read PRG/CHR"))
    BAR = re.compile(r"\[?\**\]?")

    def __init__(self, clock=time.perf_counter):
        self.clock = clock
        self.mode = "PC"  # A new CRPC HELLO always starts in PC mode.
        self.reset_operation()

    def reset_operation(self):
        """Discard a partial operation without forgetting confirmed storage mode."""
        self.armed = False
        self.started = None
        self.stars = 0
        self.pending = ""

    def _line(self, line):
        line = line.strip()
        if line in ("[Storage Mode] PC", "[Storage Mode] SD"):
            self.mode = line.rsplit(" ", 1)[1]
            self.reset_operation()
        elif line.startswith("[SD measure] "):
            self.reset_operation()  # New firmware has actual file timing.
        elif line.startswith("[+] "):
            self.reset_operation()
            self.armed = self.mode == "SD" and line in self.ROM_ACTIONS
        elif (line == "Press Button..." or line.startswith((
                "OSCR HW", "[Disconnected", "[RECONNECT]", "[CANCELLED]",
                "[ERROR", "Error:", "Fatal error", "SD Error", "[SD] open failed",
                "[SD Browser]"))):
            self.reset_operation()

    def _bar(self, fragment, now):
        if not self.armed:
            return None
        if fragment.startswith("["):
            if self.started is not None:  # Ambiguous second start: do not guess.
                self.reset_operation()
                return None
            self.started = now
        if self.started is None:
            return None
        self.stars += fragment.count("*")
        if self.stars > 19:
            self.reset_operation()
            return None
        if fragment.endswith("]"):
            elapsed = now - self.started
            valid = self.stars == 19 and elapsed > 0
            self.reset_operation()  # Only the first complete ROM progress bar.
            if valid:
                return elapsed
        return None

    def feed(self, text):
        """Process one received CRPC console frame, before GUI queueing.

        Progress is flushed as short non-newline frames. Do not wait for an
        assembled line: that would timestamp the opening bracket at completion.
        Separate LED notifications can be interleaved with those frames.
        """
        now = self.clock()
        elapsed = None
        for part in text.splitlines(keepends=True):
            fragment = part.rstrip("\r\n")
            complete = part.endswith(("\r", "\n"))
            if not self.pending and fragment and self.BAR.fullmatch(fragment):
                result = self._bar(fragment, now)
                if result is not None:
                    elapsed = result
                continue
            self.pending += fragment
            if complete:
                line, self.pending = self.pending, ""
                self._line(line)
            elif len(self.pending) > 4096:
                self.reset_operation()  # Never carry an unbounded damaged line.
        return elapsed



def format_sd_transfer(line):
    """Format one complete firmware record; no inferred ROM size or timestamps."""
    m = re.fullmatch(r"\[SD transfer\]\t(ROM|SAVE)\t(\d+)\t(\d+)\t(\d+)", line)
    if not m:
        return None
    kind, size, elapsed, write = m.groups()
    size, elapsed, write = int(size), int(elapsed), int(write)
    if not size or not elapsed or write > elapsed:
        return None
    seconds = elapsed / 1_000_000
    return (f"[SD dump speed] {kind} {size} B / {seconds:.3f} s / "
            f"{size / 1024 / seconds:.1f} KiB/s "
            f"(SD write+close {write / 1_000_000:.3f} s; "
            f"read+other {(elapsed - write) / 1_000_000:.3f} s)\n")
