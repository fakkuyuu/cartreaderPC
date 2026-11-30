# Size round 113

Base 8d4b453fbcbf33e7fd4d5238c18ce3f634f8f3c4; HW3 FLASH OFF: 196752 B flash, 5777 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round113).

| Candidate | Independent commit | Change |
|---|---|---|
| r113-control-empty-send | 82373be891c62a52098d2ec806cf223e10cbc818 | Share zero-payload control frame serialization, retaining sequence, CRC, byte order and flush. |
| r113-control-header-receive | cfaed5b32567ab5f99f50a460f9db00bc8374308 | Share six-byte response header reader including CRC initialization and per-byte deadline. |
| r113-control-trailer | 479eb54c69a52e026625330c912f540b079fcda6 | Share timed little-endian response trailer validation across three control paths. |
| r113-control-magic | 881b60fa724ba66b10985a437e426c95639647aa | Share magic validation in fixed-deadline control paths; preserve the special HELLO timeout. |
| r113-file-handle-rpc | 68448513a297b73312e275b08521a3df3b8e3a4f | Share serialization of one-byte file handles for four metadata requests. |
| r113-physical-path-offset | 9a4218629c3390481a48f3ab9708b6d27b7e4455 | Build relative SD paths at the offsets already obtained for the capacity check. |
| r113-auto-read-title-table | 334d49b1f0106c92f4a522ac9c9dcb635a00d1bb | Index the nine read-menu title pointers in program memory, keeping invalid targets rejected. |
| r113-auto-root-targets | 5a0ea84560437978003a4a0452174c2f6e825eb1 | Use the existing target-name mapping for the four direct console entries. |
| r113-auto-cache-root-title | 33cccac11d38a563d5ac2809b315fdee0e2e374a | Evaluate the root title once per menu before scanning answers and pagination. |
| r113-auto-save-ranges | 326c3c4e34f76e53bd9e51ecb77771771a995e3f | Share unsigned save-type classification, preserving N64 type 3 and unknown as errors. |
| r113-auto-clear-state | 34a6616349813ffa276b711349f3104d92c7f21f | Share the three state clears on successful completion and on manual fallback. |
| r113-auto-wait-completion | 377e6e2eda42a88768cac05007b6ead64a15d0f5 | Join the verified ROM-only and completed save exits while retaining every error and wait state. |
| r113-split-lorom-id | e87dc9924e6288ba33a0e63a2707a228c83c2d91 | Share the two special 96-bank LoROM checksum comparisons for SD and PC layout selection. |
| r113-benchmark-reset-tail | d6f505bcdf95caac52d728209862b3f3e99a7379 | Share the watchdog restart after both PC benchmark commands, preserving each delay. |
| r113-vendor-fallback-hex | fb70fb9f35ba102182f768797da74686c03c1021 | Use existing uppercase fixed hex conversion for unknown developer IDs and preserve truncation. |
| r113-ws-rom-name-join | 6512ab4687d2cc449bfb9f367114df2d36dc5d97 | Join the terminated developer code and cart ID with bounded string operations in place of formatting. |

## Conflict resubmission

Run 46423412817 integrated nine candidates, Flash 196486 B, static RAM 5777 B. Two pending PcStorage.cpp changes were independently ported to 329027dc409a40350b2029e702766f6dee25fd6e. The following SHAs link the original candidates and the retests.

| Candidate | Original SHA | Retest SHA |
|---|---|---|
| r113-retry-control-trailer | 479eb54c69a52e026625330c912f540b079fcda6 | 8bb61c4413b9028a6ad1e966131c248daa88e22e |
| r113-retry-control-magic | 881b60fa724ba66b10985a437e426c95639647aa | 7adf1e55a0ee5701befbd9cb95833d43f8d1059f |
