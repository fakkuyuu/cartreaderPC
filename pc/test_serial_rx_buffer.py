import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch

from serial_rx_buffer import configure_rx_buffer, load_rx_size, _request_windows_queue


class SerialRxBufferTests(unittest.TestCase):
    def test_settings_default_and_explicit_modes(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "transfer_settings.json"
            self.assertEqual(load_rx_size(path, self.fail), 65536)
            for settings, expected in (({}, 65536), ({"serial_rx_buffer_size": 0}, 0),
                                       ({"serial_rx_buffer_size": 65536}, 65536),
                                       ({"serial_rx_buffer_size": 262144}, 262144)):
                path.write_text(json.dumps(settings), encoding="utf-8")
                self.assertEqual(load_rx_size(path, self.fail), expected)
                self.assertEqual(json.loads(path.read_text(encoding="utf-8")), settings)

    def test_invalid_settings_use_original_setup(self):
        with tempfile.TemporaryDirectory() as root:
            path = Path(root) / "transfer_settings.json"
            for raw in ("{", "[]", '{"serial_rx_buffer_size":true}',
                        '{"serial_rx_buffer_size":-1}', '{"serial_rx_buffer_size":"65536"}'):
                path.write_text(raw, encoding="utf-8")
                log = []
                self.assertEqual(load_rx_size(path, log.append), 0)
                self.assertIn("invalid", "".join(log))

    def test_zero_and_non_windows_do_not_touch_port(self):
        with patch("serial_rx_buffer._request_windows_queue") as request:
            for platform, size, status in (("win32", 0, "original"),
                                           ("linux", 65536, "unsupported_platform")):
                log = []
                with patch("serial_rx_buffer.sys.platform", platform):
                    configure_rx_buffer(object(), size, log.append)
                self.assertIn("status=" + status, "".join(log))
            request.assert_not_called()

    def test_windows_accepted_or_rejected_is_explicit(self):
        wire = object()
        with patch("serial_rx_buffer.sys.platform", "win32"), patch(
                "serial_rx_buffer._request_windows_queue") as request:
            for result, expected in (((True, 0), "status=accepted actual_capacity=unknown"),
                                     ((False, 87), "status=rejected winerror=87")):
                log = []
                request.return_value = result
                configure_rx_buffer(wire, 65536, log.append)
                request.assert_called_with(wire, 65536)
                self.assertIn(expected, "".join(log))
                self.assertIn("tx_request=4096", "".join(log))

    def test_unavailable_windows_api_is_nonfatal(self):
        log = []
        with patch("serial_rx_buffer.sys.platform", "win32"), patch(
                "serial_rx_buffer._request_windows_queue", side_effect=AttributeError("handle")):
            configure_rx_buffer(object(), 65536, log.append)
        self.assertIn("status=unavailable", "".join(log))

    def test_setupcomm_return_and_tx_size(self):
        api = SimpleNamespace(SetupComm=Mock(return_value=1), GetLastError=Mock(return_value=87))
        wire = SimpleNamespace(_port_handle=123)
        with patch.dict("sys.modules", {"serial": SimpleNamespace(win32=api)}):
            self.assertEqual(_request_windows_queue(wire, 65536), (True, 0))
            api.SetupComm.assert_called_once_with(123, 65536, 4096)
            api.GetLastError.assert_not_called()
            api.SetupComm.return_value = 0
            self.assertEqual(_request_windows_queue(wire, 262144), (False, 87))
            api.SetupComm.assert_called_with(123, 262144, 4096)
            api.GetLastError.assert_called_once_with()


if __name__ == "__main__":
    unittest.main()
