# Unified indexed text DB experiment

Use the 24 generated txt files on both the physical SD card and the updated
CartReaderPC host. No separate legacy DB set is needed. The PC virtual SD
presents the original record body with body-relative offsets, without changing
the actual file. Edit the record body and regenerate the index after editing;
do not edit index rows by hand. For PC-assisted manual selection with physical
SD, use identical indexed files locally and on the card.

The first 64 bytes are an ASCII header, followed by 32-byte sorted ASCII
rows for the full CRC and (NES/GBA/SNES/N64 only) the recognition key.
All offsets are hexadecimal and relative to the start of the record body.
Duplicate keys select the earliest original record; a flag records uniqueness.
The body retains the original title order and three-line structure to keep
the existing parser, mapper metadata and manual selection semantics.
The generator normalizes CRLF and terminates the final record.
For all physical SD CRC/checksum searches, the indexed format is mandatory.
Old plain checksum DBs and corrupt indexed headers are rejected rather than
scanned. The 14 already-generated indexed files are unchanged and do not need
regeneration. The converter additionally supports 5200, ColecoVision, CPS3,
Intellivision, Jaguar, Lynx, Pocket Challenge W, Pokemon Mini, Supervision,
and Loopy. Loopy's primary key is its internal checksum, not a full ROM CRC.
Manual-only cartridge lists (such as msxcart.txt) and other configuration
files retain their original formats. The updated PC tool accepts indexed DBs
and existing plain host DBs; this does not restore legacy physical SD support.

Run `python pc/indexed_text_db.py sd OUTPUT_DIRECTORY`, or use the standalone
Windows converter when provided. Copy only the generated txt files to the
physical SD root. Keep other SD files as-is. No extra index files on SD.

An index is not a security checksum of the whole database. Regenerate it
after any record edit, even if the length is unchanged. Real hardware search
timing and cartridge validation are still required.
