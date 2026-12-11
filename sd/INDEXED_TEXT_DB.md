# Unified indexed text DB experiment

Only for firmware from the indexed-text experiment. The 24 generated files
replace the corresponding physical SD root text databases. Keep the editable
source files separately (and use those original databases for the PC virtual
SD / PC game-list tool). The converter also accepts an indexed text file
whose record body was edited, and rebuilds its prefix. Always regenerate
after editing; do not edit the index rows by hand. Use the same source data
for the PC game list and the physical SD.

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
Manual-only cartridge lists (such as msxcart.txt), other configuration files,
and the PC virtual SD protocol retain their original text record formats.
Use the original text files for the existing PC storage tool.

Run `python pc/indexed_text_db.py sd OUTPUT_DIRECTORY`, or use the standalone
Windows converter when provided. Copy only the generated txt files to the
physical SD root. Keep other SD files as-is. No extra index files on SD.

An index is not a security checksum of the whole database. Regenerate it
after any record edit, even if the length is unchanged. Real hardware search
timing and cartridge validation are still required.
