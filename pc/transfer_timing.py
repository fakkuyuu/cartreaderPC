"""Keep raw 2M receive time independent of deferred file writes."""


def begin_2m(entry, started):
    # No write has occurred yet. Include the first (possibly only) window.
    if entry["transfer_start"] is None:
        entry["transfer_start"] = started
        entry["transfer_last_time"] = started


def finish_2m(entry, length, elapsed):
    # Called only after all windows, final handoff and baud restoration.
    # Do not publish a validated interval for an incomplete file.
    if entry["transfer_start"] is not None and entry["transfer_bytes"] == length:
        entry["transfer_2m_elapsed"] = max(elapsed, 0.001)


def elapsed_transfer(entry, now):
    # Use exactly the receive_dump Validated interval for a 2M transfer.
    # Ordinary writes retain the existing first-write-to-close measurement.
    if "transfer_2m_elapsed" in entry:
        return entry["transfer_2m_elapsed"]
    return max(now - entry["transfer_start"], 0.001)
