# Cart Reader V15.5-PC136 USB fork

Based on [sanni/cartreader](https://github.com/sanni/cartreader), firmware V15.5.

Adds PC storage over USB without an SD card, a Windows/Python PC tool, PC-side ROM verification and database naming, and a read-only browser for copying files from the reader's SD card. Standalone SD operation is also supported.

## Status

This release targets the ATmega2560. Earlier tests used HW3 with CH340. No comprehensive hardware validation has been completed for PC136. Set cartridge voltage correctly on the hardware before use.

The Fast14 tool stores user preferences in settings.json alongside the executable. It imports ui_settings.json once. Baud history and transfer_settings.json are ignored. The device's config.txt and per-output .pc-manifest.json serve different purposes and are preserved.

Connect manually once and enable **Connect at startup** to reuse the last confirmed reader. USB adapters without a serial number are identified by their USB location where available. Keep such adapters on the same socket. Automatic connection is off by default and is independent of BootDump.

Ordinary PC writes use 512-byte frames and a 16 KiB checkpoint. The host negotiates 500 kbaud after HELLO and requests 1 Mbps for ordinary dumps. Supported ROM paths try 2 Mbps with selective retransmission without a benchmark. A refused negotiation or a timeout before the ready acknowledgement permits a normal dump. Once payload starts, errors never cause an automatic restart. The next dump negotiates afresh. The SD browser still uses dedicated SPI and 512-byte reads. Detailed log display is available from a checkbox.

Windows builds should include both native libraries as described in pc/GBA_NATIVE_RX.md and pc/GBA_NATIVE_DOUBLE_REPAIR.md. Hybrid RX and native CRC repair are selected automatically when available. The old experimental JSON switches in those notes no longer apply.

GBA, SNES and Mega Drive PC62 dumps matched previously obtained SHA256 values in user hardware tests. Other hardware and software paths still need testing. Firmware SRAM is constrained; successful compilation does not establish compatibility with every cartridge.

## Source layout

- `Cart_Reader/`: firmware source. Select your hardware and console modules in Config.h before compiling.
- `pc/`: Python PC tool; install dependencies from `requirements.txt` and run `cartreader_pc.py`.
- `PC136.md`: release changes and setup instructions in Japanese and English.

Use matching firmware and PC tool builds for the full set of supported modes. The source launch reads configuration and databases from its parent directory. Use the indexed databases in the Portable package for PC and SD. From source, see sd/INDEXED_TEXT_DB.md to generate them. ROMs and save data are not included.

The upstream firmware license and notices are retained in `Cart_Reader/LICENSE.txt`. New PC code is GPL-3.0-or-later. Development assistance: OpenAI Codex.
