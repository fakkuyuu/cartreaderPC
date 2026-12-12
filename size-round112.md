# Size round 112

Base 6ac43503906766910f1bcd678c7f46885124a974; HW3 FLASH OFF: 197064 B flash, 5813 B static RAM. Sixteen independent candidates; up to sixteen concurrent builds. 14 new plus two tracked round 110 conflict resubmissions. Source selection checked against round 111 final ELF (PC menu handler 3948 B). Hardware tests pending. Actions records measured deltas and integration on the results branch under size-measurements (round112).

| Candidate | Independent commit | Change |
|---|---|---|
| r112-baud-probe-round-loop | f832b22af778b53dfbefb3208146b93d5786e015 | Resolve round 110 conflict onto round 111; retain the shared rates table and new benchmark result reporting. Original: 54b47c1b0b1a742950f02d480a3f8058dd85c67f (run 46392149717). |
| r112-unit-label-suffixes | 49aac2b334c44041c74be8955bd2fea0d272ba22 | Resolve round 110 conflict; reuse four literal suffixes while preserving the already integrated shared definitions. Original: b84e92f620522b783961e813e00e298b5cd1d6f2 (run 46392149717). |
| r112-baud-probe-negotiation | eb2780dd0ac5337c5c65a4c1382c33d08ad97e4b | Share the pre-probe log and host handshake with unchanged baud rates, error paths, waits and flush order. |
| r112-browser-copy-status | b0c74391a16035d6584f819393498a80eb9cb3ba | Share copy begin and completion captions while preserving exact serial bytes, token and flush boundaries. |
| r112-ngp-three-large-cart-ids | 1f0259453a94d850fbeb82fc6f40493871b5dee5 | Recognize the three forced-size titles from their already formatted four-digit ID; all 65536 IDs checked. |
| r112-direct-menu-hex-reader | 8c033c96c1266f9893bb5a9b197fc14c6d8e1130 | Share 2/8-digit PC menu parsing including per-digit deadline, missing-byte substitution, and strtoul behavior. |
| r112-browser-bounded-row-labels | f77d09bca8c80d7f556d85fad88b22265a56967a | Build directory and file labels by bounded copying with the original slash and truncation; store the empty-folder text in flash. |
| r112-pc-menu-page-navigation | 0c9b1ef16567da2916eb47032f1a05fea0909b94 | Share next/previous command dispatch, keeping single-page fallthrough, boundary acknowledgements and return codes. |
| r112-n64-db-fixed-width-fields | 14886d14ee69f284eb33d55956239aebf082abbb | Share bounded DB field reads including termination after short reads and on -1; retain offsets and conversion. |
| r112-ws-rom-output-paths | 46189d190e3e5c57fe7ee8bc560e99189b0c7687 | Move filename and numbered ROM directory formats to flash without changing path limits or WS/WSC extensions. |
| r112-sfm-header-crc-text | cb7d3017d11d124e605e6ec957032bca25b6bd23 | Render the same full eight-digit uppercase header CRC with the established fixed-width formatter. |
| r112-pc-control-mode-prefix | 6d6db4c37314383afb0ff0414caad58b73ef2d25 | Share the prefix for four control-mode lines. Preserve the original bytes and newline-triggered console flush. |
| r112-db-record-key-terminators | 2fefbf7c53b65a5f34e6a3665738062c1a79b223 | Copy each search key together with its terminator. Preserve capacity checks, optional second key and frame length. |
| r112-db-save-next-directory | eef7b92794c1552a23b8032783811732c2d63b78 | Advance the folder counter at one point; preserve retries, wraparound, failure state and EEPROM writes. |
| r112-core-padded-hex-halves | 49049f5527a3057bc7bd9a69c50b4c351e859221 | Reuse the existing 16-bit printer for each half. Preserve byte order, leading zeroes and all output sinks. |
| r112-n64-save-type-error | 2d73f29699c05b3718dbd566d5598a6752daa6bd | Use one out-of-line invalid-save-type diagnostic, leaving all original guards and fatal error behavior intact. |
