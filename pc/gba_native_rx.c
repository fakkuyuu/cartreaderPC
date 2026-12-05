/* Win32-only mode-39 read shim. Borrow the existing pySerial HANDLE and
 * OVERLAPPED; do not open, configure, purge, close or write to the port. */
#include <stdint.h>
#include <windows.h>

#define EXPORT __declspec(dllexport)
enum {
    CALLS, BYTES, EMPTY_READS, EMPTY_QUEUE, SYNC_READS, PENDING_READS,
    MAX_QUEUE, CAPPED_READS, COMM_ERROR_READS, COMM_ERROR_OR,
    CE_RXOVER_READS, CE_OVERRUN_READS, CE_FRAME_READS, CE_RXPARITY_READS,
    CE_BREAK_READS, QUEUE_CHECKS, READFILE_CALLS, DRAIN_READS, DRAIN_BYTES,
    LAST_ERROR, STAT_COUNT
};

EXPORT uint32_t gba_rx_abi(void) { return 3; }
EXPORT uint32_t gba_rx_overlapped_size(void) { return (uint32_t)sizeof(OVERLAPPED); }
EXPORT uint32_t gba_rx_stat_count(void) { return STAT_COUNT; }

static int queue_size(HANDLE port, DWORD *queued, uint64_t *stats) {
    DWORD flags = 0;
    COMSTAT status = {0};
    ++stats[QUEUE_CHECKS];
    if (!ClearCommError(port, &flags, &status)) {
        stats[LAST_ERROR] = GetLastError();
        return 0;
    }
    if (flags) {
        ++stats[COMM_ERROR_READS];
        stats[COMM_ERROR_OR] |= flags;
        if (flags & CE_RXOVER) ++stats[CE_RXOVER_READS];
        if (flags & CE_OVERRUN) ++stats[CE_OVERRUN_READS];
        if (flags & CE_FRAME) ++stats[CE_FRAME_READS];
        if (flags & CE_RXPARITY) ++stats[CE_RXPARITY_READS];
        if (flags & CE_BREAK) ++stats[CE_BREAK_READS];
    }
    if (status.cbInQue > stats[MAX_QUEUE]) stats[MAX_QUEUE] = status.cbInQue;
    *queued = status.cbInQue;
    return 1;
}

/* The event has been reset. Complete this operation before reusing ov. */
static int32_t read_once(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                         DWORD wanted, uint32_t capacity, uint64_t *stats) {
    DWORD count = 0;
    if (wanted > capacity) {
        ++stats[CAPPED_READS];
        wanted = capacity;
    }
    ++stats[READFILE_CALLS];
    if (ReadFile(port, buffer, wanted, NULL, ov)) {
        ++stats[SYNC_READS];
    } else {
        DWORD error = GetLastError();
        if (error != ERROR_IO_PENDING) {
            stats[LAST_ERROR] = error;
            return -1;
        }
        ++stats[PENDING_READS];
    }
    if (!GetOverlappedResult(port, ov, &count, TRUE)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    if (count > wanted) {
        stats[LAST_ERROR] = ERROR_INVALID_DATA;
        return -1;
    }
    stats[BYTES] += count;
    return (int32_t)count;
}

/* Keep the original auto-size read as the A/B control. In drain mode,
 * after a successful one-byte wait on an empty queue, inspect the queue
 * once more and append at most its current contents. No fixed-size wait,
 * loop, second outstanding read or COMMTIMEOUTS change. */
static int32_t read_chunk(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                          uint32_t capacity, uint64_t *stats, int drain) {
    DWORD queued;
    int32_t count;
    ++stats[CALLS];
    if (!capacity || capacity > INT32_MAX) {
        stats[LAST_ERROR] = ERROR_INVALID_PARAMETER;
        return -1;
    }
    if (!ResetEvent(ov->hEvent)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    if (!queue_size(port, &queued, stats)) return -1;
    if (!queued) ++stats[EMPTY_QUEUE];
    count = read_once(port, ov, buffer, queued ? queued : 1, capacity, stats);
    if (count < 0) return -1;
    if (!count) ++stats[EMPTY_READS];
    if (drain && !queued && count == 1 && capacity > 1) {
        int32_t extra;
        if (!queue_size(port, &queued, stats)) return -1;
        if (!queued) return count;
        if (!ResetEvent(ov->hEvent)) {
            stats[LAST_ERROR] = GetLastError();
            return -1;
        }
        ++stats[DRAIN_READS];
        extra = read_once(port, ov, buffer + count, queued, capacity - count, stats);
        if (extra < 0) return -1;
        stats[DRAIN_BYTES] += (uint32_t)extra;
        count += extra;
    }
    return count;
}

EXPORT int32_t gba_rx_read(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                          uint32_t capacity, uint64_t *stats) {
    return read_chunk(port, ov, buffer, capacity, stats, 0);
}

EXPORT int32_t gba_rx_read_drain(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                                uint32_t capacity, uint64_t *stats) {
    return read_chunk(port, ov, buffer, capacity, stats, 1);
}

/* Mode 39 only. The caller saves/restores COMMTIMEOUTS around payload I/O.
 * Leave the write timeouts intact and never reconfigure baud, DCB or queues. */
EXPORT uint32_t gba_rx_timeouts_size(void) { return (uint32_t)sizeof(COMMTIMEOUTS); }

EXPORT int32_t gba_rx_packet_begin(HANDLE port, COMMTIMEOUTS *saved,
                                  uint64_t *stats) {
    COMMTIMEOUTS packet;
    if (!GetCommTimeouts(port, saved)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    packet = *saved;
    packet.ReadIntervalTimeout = 0;
    packet.ReadTotalTimeoutMultiplier = 0;
    packet.ReadTotalTimeoutConstant = 1;
    if (!SetCommTimeouts(port, &packet)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    return 0;
}

EXPORT int32_t gba_rx_packet_end(HANDLE port, COMMTIMEOUTS *saved,
                                uint64_t *stats) {
    if (!SetCommTimeouts(port, saved)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    return 0;
}

/* Match the observed 32-byte USB delivery unit. Request at least 32 B,
 * or the larger already queued amount, with one overlapped read. A short
 * tail is returned after the driver's nominal 1 ms total timeout. */
EXPORT int32_t gba_rx_read_packet(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                                 uint32_t capacity, uint64_t *stats) {
    DWORD queued;
    int32_t count;
    ++stats[CALLS];
    if (!capacity || capacity > INT32_MAX) {
        stats[LAST_ERROR] = ERROR_INVALID_PARAMETER;
        return -1;
    }
    if (!ResetEvent(ov->hEvent)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    if (!queue_size(port, &queued, stats)) return -1;
    if (!queued) ++stats[EMPTY_QUEUE];
    count = read_once(port, ov, buffer, queued < 32 ? 32 : queued, capacity, stats);
    if (count == 0) ++stats[EMPTY_READS];
    return count;
}
