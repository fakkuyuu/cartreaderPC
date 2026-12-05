/* Win32-only mode-39 read shim. Borrow the existing pySerial HANDLE and
 * OVERLAPPED; do not open, configure, purge, close or write to the port. */
#include <stdint.h>
#include <windows.h>

#define EXPORT __declspec(dllexport)
enum {
    CALLS, BYTES, EMPTY_READS, EMPTY_QUEUE, SYNC_READS, PENDING_READS,
    MAX_QUEUE, CAPPED_READS, COMM_ERROR_READS, COMM_ERROR_OR,
    CE_RXOVER_READS, CE_OVERRUN_READS, CE_FRAME_READS, CE_RXPARITY_READS,
    CE_BREAK_READS, LAST_ERROR, STAT_COUNT
};

EXPORT uint32_t gba_rx_abi(void) { return 1; }
EXPORT uint32_t gba_rx_overlapped_size(void) { return (uint32_t)sizeof(OVERLAPPED); }
EXPORT uint32_t gba_rx_stat_count(void) { return STAT_COUNT; }

/* Match the auto-size blocking read with the caller's existing nonzero
 * COMMTIMEOUTS. One ClearCommError supplies the size and diagnostics.
 * There is at most one outstanding read, on the original receiver thread.
 * A failed read is fatal to the experiment, not a silent mid-stream switch. */
EXPORT int32_t gba_rx_read(HANDLE port, OVERLAPPED *ov, uint8_t *buffer,
                          uint32_t capacity, uint64_t *stats) {
    DWORD flags = 0, count = 0, wanted;
    COMSTAT status = {0};
    ++stats[CALLS];
    if (!capacity || capacity > INT32_MAX) {
        stats[LAST_ERROR] = ERROR_INVALID_PARAMETER;
        return -1;
    }
    if (!ResetEvent(ov->hEvent) || !ClearCommError(port, &flags, &status)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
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
    wanted = status.cbInQue;
    if (!wanted) {
        ++stats[EMPTY_QUEUE];
        wanted = 1;
    }
    if (wanted > capacity) {
        ++stats[CAPPED_READS];
        wanted = capacity;
    }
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
    /* Always finish the overlapped operation before returning the buffer.
     * The pySerial read event remains valid and cancel_read targets it.
     * An aborted operation is reported as a failed transfer. */
    if (!GetOverlappedResult(port, ov, &count, TRUE)) {
        stats[LAST_ERROR] = GetLastError();
        return -1;
    }
    if (count > wanted) {
        stats[LAST_ERROR] = ERROR_INVALID_DATA;
        return -1;
    }
    stats[BYTES] += count;
    if (!count) ++stats[EMPTY_READS];
    return (int32_t)count;
}
