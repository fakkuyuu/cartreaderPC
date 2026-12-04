"""Experimental Windows serial receive-queue recommendation (pySerial 3.5)."""
import json
import sys

DEFAULT_RX_SIZE = 65536
RX_SIZES = (0, 65536, 262144)
TX_SIZE = 4096


def load_rx_size(path, log):
    try:
        settings = json.loads(path.read_text(encoding="utf-8"))
        size = settings.get("serial_rx_buffer_size", DEFAULT_RX_SIZE)
    except FileNotFoundError:
        return DEFAULT_RX_SIZE
    except (OSError, ValueError, AttributeError):
        log("[Serial RX buffer] invalid settings; using original queue setup\n")
        return 0
    if type(size) is not int or size not in RX_SIZES:
        log("[Serial RX buffer] invalid serial_rx_buffer_size; using original queue setup\n")
        return 0
    return size


def _request_windows_queue(wire, size):
    from serial import win32

    # pySerial 3.5 set_buffer_size() discards SetupComm's BOOL return.
    # Use its Windows handle to distinguish success from rejection. Do not
    # claim the actual queue capacity: the driver may ignore the recommendation.
    if win32.SetupComm(wire._port_handle, size, TX_SIZE):
        return True, 0
    return False, win32.GetLastError()


def configure_rx_buffer(wire, size, log):
    """Request the queue once after open, before application-level serial I/O."""
    if size == 0:
        log("[Serial RX buffer] request=0 status=original\n")
        return
    if sys.platform != "win32":
        log(f"[Serial RX buffer] request={size} status=unsupported_platform\n")
        return
    try:
        accepted, error = _request_windows_queue(wire, size)
    except (ImportError, AttributeError, OSError) as exc:
        log(f"[Serial RX buffer] request={size} status=unavailable error={exc}\n")
        return
    if accepted:
        log(f"[Serial RX buffer] request={size} tx_request={TX_SIZE} "
            "status=accepted actual_capacity=unknown\n")
    else:
        log(f"[Serial RX buffer] request={size} tx_request={TX_SIZE} "
            f"status=rejected winerror={error}\n")
