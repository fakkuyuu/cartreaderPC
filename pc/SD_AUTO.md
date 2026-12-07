# Host-only SD Auto expansion (phase 37 base)

Base: 909144253f442b0c21be4313acc4f9b6f507c382. All changes are in pc/; no firmware changes and no Actions. Rebuild only the Windows EXE with the existing build process.

Reuse the PC Auto menu state machine, including cartridge identification, ROM -> SAVE ordering, named menu choices, stopping on manual prompts, cancellation and disconnect. BootDump also accepts the confirmed SD setting, once per observed startup.

- GBA/SNES/N64/MD: keep required SD measure/transfer/result records.
- GB: keep the structured ROM result. Regular SRAM Saved to, MBC7 Done, and MBC6 1.03 MB / OK are different save endings.
- NES: confirm only a CRC-identified DB candidate with Mapper/PRG/CHR/RAM settings. Stop on no data, DB miss, manual title/mapper/size selection, or missing full-ROM DB CRC match. Read iNES Rom, not raw chip dump. Save only when RAM SIZE > 0, requiring RAM FILE DUMPED and its CRC reread.
- PCE: select the requested HuCARD swap variant, require detected size and complete ROM DB CRC match. Never choose RAM Bank, forced size, or Flash.
- WS: require internal checksum match and full ROM DB CRC match. Save only for a known SRAM/EEPROM size.
- GB/NES/WS saves without structured results: return to the same read menu only after the observed save-ending prompt. List the reported save folder using the existing read-only SD browser protocol. Require exactly one payload with the expected extension and size. Ignore TXT metadata. Directory listing checks existence and size, not byte-for-byte save equality. NES save CRC is a readback value, not comparison to a separate reference.
- For NES/PCE/WS, the existing physical-SD CRC reread and DB match text attest ROM payload matching; this does not independently attest rename, NES header rewrite, sync status or separate SHA256. If structured records start, their success is mandatory. Normal and verbose CRC readback captions are supported.
- Errors, red LED, reset, wrong storage, missing completion, mismatched file evidence and unexpected menus stop automatic input. No cartridge write/erase commands.

Tests: python -m unittest discover -s pc -p 'test_*.py'. Hardware and Windows EXE validation remain required. Test each new target with known ROM, save and no-save as applicable. Check NES DB miss and manual mapper paths. Keep same COM5 settings and existing phase37 firmware.
