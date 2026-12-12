# Connected SD measurement and Auto (phase 1)

Base: 4e06971d57c7b4656a0127f27eaecf7e6b473e43. No changes to raw PC retry transports or ROM bus timing. Experimental branch only; no Actions.

- GBA, SNES, N64 and MD read-ROM/read-save menu actions emit explicit physical-SD telemetry when a host is connected. Offline BootDump and existing PC Auto remain separate. Other SD Auto targets and SD BootDump are not enabled yet.
- Primary file open-to-successful/failed sync+close time is measured with AVR micros(); actual file length is reported. Accumulated local write and sync/close duration is separated. The difference is read+other (GPIO reads, progress and other overhead), not a pure GPIO benchmark. CRC post-pass and post-dump DB search are measured separately; N64 inline CRC is included in the transfer interval. Cartridge identification and metadata/rename/log creation are not included in these phase metrics.
- The existing compareCRC path remains authoritative, including DB-match and internal-checksum failures. The host sees explicit [SD result] ROM/SAVE OK/FAIL bytes=N. No guess from a progress bar or PC [SAVED]/[VERIFY]. SD Auto stops on missing/failed/malformed result, unexpected menus, unknown save type, and expected-size mismatch where known. All writes are read-only cartridge operations; SD close status is checked.
- [SD transfer] raw fields (kind, bytes, elapsed_us, write_us) are formatted in the host Storage console receive path into [SD dump speed]. Legacy firmware retains its old host-only progress timer. The new marker disarms that timer for the measured action.
- Connected SD root .txt database opens already use the PC backend; physical standalone/no-PC DB lookup needs a separate experiment. No DB or CRC acceleration in this phase.

Validation: build HW3/HW5 and run PC regressions, including test_sd_connected_dump.py. Test the five existing ROMs twice in SD mode, manual and Auto; compare ROM CRC32 and SHA256 from the SD card with existing PC dump reference. Test SNES Mario RPG save and any other known save, verify bytes. Test missing DB, interrupted writes/old firmware and unexpected menu paths without automatic next operation. Preserve existing local EXE timing fixes and phase3 test correction; no GitHub Actions. Rebuild EXE from this branch. Record all-enabled HW3 Flash/RAM for comparison.

## Physical SD open fix

N64 hardware report: the actual CRC32 matched AEC21C28, but [SD result] reported FAIL bytes=0 and no [SD transfer] was emitted. The primary output is opened O_RDWR | O_CREAT, whereas O_WRITE aliases O_WRONLY in SdFat; the two access-mode values are distinct. Detect tracking at successful physical file open using local.isFile() && local.isWritable(), not a bit test on O_WRITE. All four supported consoles use the same tracking hook. Keep the positive close/size/CRC/DB checks unchanged; do not turn FAIL into success based on console text.
