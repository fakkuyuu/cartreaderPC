// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// R48. The first 16 pages and the next 16 pages each use one byte of
// message ID. The overload identifies the bank. Group by output routine
// to share code and keep board-specific strings in the final pages.
// Each page holds 1..16 sorted, distinct strings. Text not in this catalog
// still works through UI_LABEL. No external generation step is needed.

#define UI_PAGE_0(X) \
  X(" (fast)") \
  X(" -> Error") \
  X(" -> Not found") \
  X(" -> OK") \
  X(" Errors") \
  X(" KBit") \
  X(" MBit") \
  X(" Mbit") \
  X(" Mbits") \
  X(" Timeout") \
  X(" banks)") \
  X(" banks,") \
  X(" blocks ") \
  X(" found.") \
  X(" matches.") \
  X(" words did not verify.")

#define UI_PAGE_1(X) \
  X("(Ignore if no battery)") \
  X("/...") \
  X("128B") \
  X("256 KB") \
  X("29EE020 / W29C020") \
  X("2nd half") \
  X("512 KB") \
  X("ABC[D]") \
  X("AB[C]D") \
  X("ATTENTION 3/5 setting") \
  X("A[B]CD") \
  X("All tests passed.") \
  X("Always power cycle") \
  X("Attention") \
  X("Attention: Use 3.3V!") \
  X("B did not verify.")

#define UI_PAGE_2(X) \
  X("Banks Used: 32/64") \
  X("Banks Used: 64/64") \
  X("Blankcheck") \
  X("CARTRIDGE ERROR") \
  X("CFI Query failed!") \
  X("CHR Size:") \
  X("CRC not found in database") \
  X("Can't open file on SD") \
  X("Can't write to this cartridge") \
  X("Cannot create save TXT") \
  X("Cannot read saved file for CRC32") \
  X("Cart Info") \
  X("Cart has no ROM") \
  X("Cart has no SRAM") \
  X("Cart has no Save") \
  X("Cart has no Sram")

#define UI_PAGE_3(X) \
  X("Cartridge Error: WS header unreadable") \
  X("Cartridge Reader") \
  X("Cartridge unknown") \
  X("Check Cartridge Connection") \
  X("Check cart connection") \
  X("Checksum Error") \
  X("Controller Pak was") \
  X("Corrected header") \
  X("Correcting size") \
  X("Could not write save TXT") \
  X("DUMP ROM 1ST") \
  X("Database missing") \
  X("Does not have ROM") \
  X("Does not have SRAM") \
  X("Done.") \
  X("Empty save file")

#define UI_PAGE_4(X) \
  X("Erase Error!") \
  X("Erase OK!") \
  X("Erase failed") \
  X("Erasing failed") \
  X("Erasing...") \
  X("Error: Clock Generator") \
  X("Error: Flash has too few banks!") \
  X("Error: No save found.") \
  X("Error: Not blank") \
  X("Error: Time Out") \
  X("F0088H0") \
  X("FLASH NOT DETECTED OR SECTOR PROTECTED") \
  X("FLASH NOT FOUND") \
  X("FLASH Type: ") \
  X("Failed to open rom") \
  X("FastROM")

#define UI_PAGE_5(X) \
  X("File path too long") \
  X("Finished") \
  X("Finished successfully") \
  X("First 40 bytes:") \
  X("Flash Found") \
  X("Flashing failed, time out!") \
  X("Flashrom Writer 16bit") \
  X("Flashrom Writer 8bit") \
  X("Fujitsu MSP55LV128N") \
  X("GAMEPAK ERROR") \
  X("GB Smart Cartridge.") \
  X("GBA FASTCRC header directory") \
  X("GBA FASTCRC header read failed") \
  X("GG Header:") \
  X("HEADER CHECKSUM ERROR") \
  X("Header is correct")

#define UI_PAGE_6(X) \
  X("HiROM") \
  X("Hirom All Timeout") \
  X("ID Flashrom") \
  X("Initializing...") \
  X("Intel 4000L0YBQ0") \
  X("Intel 4400L0ZDQ0") \
  X("Intel PC28F256M29") \
  X("Invalid Checksum") \
  X("J3A detected") \
  X("Kbit") \
  X("LH28F016SUT detected") \
  X("LoROM") \
  X("MBit x16") \
  X("MSX READER") \
  X("MX26L6420 detected") \
  X("MX29F1610 detected")

#define UI_PAGE_7(X) \
  X("Macronix MX29GL128E") \
  X("Mbit") \
  X("Mbit ") \
  X("Menu") \
  X("NES CART READER") \
  X("NESmaker Flash Found") \
  X("NGP Cart Info") \
  X("NGPColor") \
  X("NGPMonochrome") \
  X("NP Cartridge's") \
  X("NP Cartridge.") \
  X("No data found.") \
  X("No save for this game") \
  X("No save or unsupported type") \
  X("None") \
  X("Nope")

#define UI_PAGE_8(X) \
  X("Normal CFI x16 Mode") \
  X("Normal CFI x8 Mode") \
  X("Not CD Backup RAM Cart") \
  X("Not empty") \
  X("OS sectors are protected!") \
  X("PRG Size:") \
  X("Please change the") \
  X("Please enable module") \
  X("Power OFF if Unsure!") \
  X("Press Button to") \
  X("Press any button to") \
  X("Press button for") \
  X("RAM FILE DUMPED!") \
  X("RAM FILE FAILED!") \
  X("RAM SIZE 0K") \
  X("RAM bank size: 2KB")

#define UI_PAGE_9(X) \
  X("Read pack completed") \
  X("Read-only Mode!") \
  X("Remove all Cartridges") \
  X("Repro Cartridge.") \
  X("Restoring from ") \
  X("Rom header corrupt") \
  X("S29GL032M detected") \
  X("S29GL064M detected") \
  X("S29GL064N detected") \
  X("SD INIT") \
  X("SD log sync failed") \
  X("SECTOR NOT ERASED") \
  X("SMS Header:") \
  X("SMS/GG header not found") \
  X("SRAM FAILED - CHECK BATTERY") \
  X("SST 28LF040")

#define UI_PAGE_10(X) \
  X("SST 39SF010") \
  X("ST M29W128GH") \
  X("Save Type Error") \
  X("Saved successfully") \
  X("Savetype Error") \
  X("Searching database") \
  X("Searching database...") \
  X("Select on reader or PC: _") \
  X("Select your cartridge") \
  X("Self Test") \
  X("SlowROM") \
  X("Sufami Turbo adapter") \
  X("Switch to HiRom failed") \
  X("Switched CFI x16 Mode") \
  X("Switched CFI x8 Mode") \
  X("Testing Clock Generator")

#define UI_PAGE_11(X) \
  X("This can erase") \
  X("This will erase your") \
  X("This will overwrite SRAM") \
  X("Type: 29L1100KC-15B0") \
  X("UNKNOWN FLASHROM") \
  X("Unknown (set manually)") \
  X("Unknown Flash") \
  X("Unknown Flash ID") \
  X("Unknown S29GL Type") \
  X("Unknown flashrom") \
  X("Unknown save type") \
  X("Verfied OK") \
  X("Verification ERROR!") \
  X("Verification Failed") \
  X("Verified OK") \
  X("Verify OK...")

#define UI_PAGE_12(X) \
  X("Verifying...") \
  X("WARNING!!!") \
  X("Warning:") \
  X("Warning: This will erase") \
  X("Writing File: ") \
  X("Writing flash (Audio)") \
  X("Writing flash (WR)") \
  X("Writing flash MBC1 (Audio)") \
  X("Writing flash MBC1 (WR)") \
  X("Writing flash MBC3 (Audio)") \
  X("Writing flash MBC3 (WR)") \
  X("Writing flash MBC5 (Audio)") \
  X("Writing flash MBC5 (WR)") \
  X("Writing...") \
  X("[#] [A] [B] [C] [D] [E] [F]") \
  X("[+] Reset")

#define UI_PAGE_13(X) \
  X("[A]BCD") \
  X("[G] [H] [ I ] [J] [K] [L] [M]") \
  X("[MD SD] 1 KiB batch buffer allocation failed; using 512-byte writes") \
  X("[Menu] entering SNES") \
  X("[N] [O] [P] [Q] [R] [S] [T]") \
  X("[SD Browser] PC88 tool required or invalid command") \
  X("[SD Browser] request failed") \
  X("[SD] Cannot open OSCR_LOG.txt") \
  X("[Storage Mode] PC") \
  X("[Storage Mode] SD") \
  X("[Storage Mode] SD init failed; PC retained") \
  X("[U] [V] [W] [X] [Y] [Z] [?]") \
  X("a second game") \
  X("before continuing!") \
  X("before reading") \
  X("cart and try again")

#define UI_PAGE_14(X) \
  X("cartreader directly") \
  X("d) Next page") \
  X("github.com/sanni") \
  X("if you want to flash") \
  X("ignore or clean") \
  X("ignore or powercycle") \
  X("manual config") \
  X("manual configuration") \
  X("mapping data") \
  X("no data received") \
  X("not dumped due to a") \
  X("or missing") \
  X("or powercycle if SA1") \
  X("passed") \
  X("start sram testing") \
  X("switch on the cart")

#ifdef HW3
#define UI_PAGE_15(X) \
  X("And turn the EEP switch on.") \
  X("Press right to select") \
  X("Select Mapper:") \
  X("to B2 (Bank 2)") \
  X("to try again") \
  X("u) Previous page") \
  X("was not found.") \
  X("your flashrom/repro") \
  X("your save games")
#else
#define UI_PAGE_15(X) \
  X("to B2 (Bank 2)") \
  X("to try again") \
  X("u) Previous page") \
  X("was not found.") \
  X("your flashrom/repro") \
  X("your save games")
#endif

#define UI_PAGE_16(X) \
  X(" != ") \
  X(" != 0x") \
  X(" -> ") \
  X(" 8MBit 29F800") \
  X(" Banks") \
  X(" Byte") \
  X(" CFI ") \
  X(" Data: ") \
  X(" SELECTED") \
  X(" Size: ") \
  X(" avr_selected=") \
  X(" dedicated=") \
  X(" or ") \
  X(" scheduled=") \
  X("(compat. MX29L1101)") \
  X("/4 - ")

#define UI_PAGE_17(X) \
  X("1.03 MB") \
  X("128 KB") \
  X("2025 FW ") \
  X("32 Byte") \
  X("512 Byte") \
  X("Adittional checksum...") \
  X("Bank ") \
  X("Banks: ") \
  X("Blank check...") \
  X("Blankcheck...") \
  X("Block Number: ") \
  X("CHR SIZE: ") \
  X("CRC1: ") \
  X("CRC32... ") \
  X("CRC: ") \
  X("Calculating Checksum")

#define UI_PAGE_18(X) \
  X("Cartridge read error") \
  X("Check voltage") \
  X("Checksum matches") \
  X("Checksum... ") \
  X("Chip") \
  X("Chip erase...") \
  X("Chip1 SRAM") \
  X("ChkS: ") \
  X("Clock Generator not found") \
  X("Code: ") \
  X("Consistency check ") \
  X("Controller Pak not found") \
  X("Controller not found") \
  X("Could not erase flash") \
  X("DB index invalid") \
  X("DB selection invalid")

#define UI_PAGE_19(X) \
  X("Data line LOW") \
  X("Detected size: ") \
  X("Detecting...") \
  X("Dumping HiRom...") \
  X("Dumping LoRom...") \
  X("Dumping SDD1 HiRom") \
  X("Dumping SPC7110 HiRom") \
  X("E28F") \
  X("ERASING CHR...") \
  X("ERASING PRG...") \
  X("Enable Write...") \
  X("Eprom verified OK") \
  X("Erasing Chip") \
  X("Erasing EEPROM...") \
  X("Erasing OS...") \
  X("Erasing flash")

#define UI_PAGE_20(X) \
  X("Erasing flash...") \
  X("Erasing pack...") \
  X("Error erasing FLASH sector.") \
  X("Error writing to FLASH.") \
  X("Error: Must use BS-X cart") \
  X("Error: Pin ") \
  X("Error: Unknown flashrom") \
  X("Error: Wrong Flash ID") \
  X("ExHiRom") \
  X("FAIL") \
  X("FLASH FILE WRITTEN!") \
  X("FLASH ID: ") \
  X("FLASH NOT DETECTED") \
  X("Failures at ") \
  X("File is too big.") \
  X("File must be 1MB")

#define UI_PAGE_21(X) \
  X("File must be 2KB") \
  X("File size: ") \
  X("File:") \
  X("Filesize: ") \
  X("Finished reading") \
  X("Finished reading.") \
  X("Flash ID: ") \
  X("Flash Size: ") \
  X("Flash Type: ") \
  X("Flash:") \
  X("Flashing OS ") \
  X("Flashram unknown") \
  X("Flashrom erased") \
  X("Flashrom erased.") \
  X("Flashrom is empty") \
  X("Flashrom is empty.")

#define UI_PAGE_22(X) \
  X("Flashrom verified OK") \
  X("Forced size: ") \
  X("Found") \
  X("GBA FASTCRC block order") \
  X("GBA FASTCRC unsupported size") \
  X("GBA FASTCRC write failed") \
  X("GBA ROM chdir failed") \
  X("GBA ROM mkdir failed") \
  X("GBA ROM path too long") \
  X("GBA.txt missing") \
  X("Game: ") \
  X("HDR: ") \
  X("Has ") \
  X("Header CRC32: ") \
  X("Header Checksum: ") \
  X("ICs: ROM ")

#define UI_PAGE_23(X) \
  X("ID Type 1: ") \
  X("ID Type 2: ") \
  X("ID: ") \
  X("Internal checksum...") \
  X("Lock-on checksum...") \
  X("Locking EEPROM...") \
  X("MAPPER ") \
  X("MAPPER:   ") \
  X("Macronix MX29LV640") \
  X("More than ") \
  X("Operation took : ") \
  X("Operation took: ") \
  X("PRG SIZE: ") \
  X("Passed") \
  X("PcConsole EEPROM: ") \
  X("Please power cycle")

#define UI_PAGE_24(X) \
  X("Please reseat cartridge") \
  X("Please turn off the power.") \
  X("Please wait...") \
  X("Powercycle SFM cart") \
  X("Press button to reset") \
  X("Program Error 0x") \
  X("RAM FILE WRITTEN!") \
  X("RAM SIZE ") \
  X("RAM SIZE: ") \
  X("ROM file not ExROM") \
  X("Reading Mapping...") \
  X("Reading Rom...") \
  X("Reading Sram...") \
  X("Reading...") \
  X("Resetting...") \
  X("Restored OK")

#define UI_PAGE_25(X) \
  X("Result: ") \
  X("Rom.GB") \
  X("SD CRC32 invalid position") \
  X("SD CRC32 seek failed") \
  X("SD ERROR") \
  X("SD FASTCRC incomplete/close failed") \
  X("SD FASTCRC write failed") \
  X("SD ROM reserve/restore failed") \
  X("SN: ") \
  X("SNES FASTCRC incomplete/close failed") \
  X("SNES FASTCRC invalid output") \
  X("SRAM verified OK") \
  X("SRAM writing finished") \
  X("ST M29W128GL") \
  X("Save CRC32: ") \
  X("Save Lib: ")

#define UI_PAGE_26(X) \
  X("Save Size: ") \
  X("Save Type: ") \
  X("Save number ") \
  X("Save writing finished") \
  X("Save: ") \
  X("Saved as ") \
  X("Saved to ") \
  X("Saved to NP/") \
  X("Saving N64/MPK/") \
  X("Saving RAM to ") \
  X("Saving as GB/GBS/") \
  X("Saving as NP/") \
  X("Saving chip report to ") \
  X("Sector erase...") \
  X("Slot Number: ") \
  X("Spansion S29GL128N")

#define UI_PAGE_27(X) \
  X("Spansion S29GL256N") \
  X("Sram verified OK") \
  X("Sram: ") \
  X("Switch to HiRom...") \
  X("System: ") \
  X("Testing 1K resistor ") \
  X("Testing short between pins") \
  X("Testing short to GND") \
  X("ToC: ") \
  X("Turn Cart Reader off now") \
  X("Type: ") \
  X("Type: MN63F81MPN") \
  X("Type: MX29L1100") \
  X("Type: MX29L1101") \
  X("UNKNOWN ") \
  X("Unknown Command")

#define UI_PAGE_28(X) \
  X("Unknown Sram Base") \
  X("Unknown manufacturer") \
  X("Unlock failed") \
  X("Unlocking EEPROM...") \
  X("Using ") \
  X("Using manual selection") \
  X("Verify failed") \
  X("Verify...") \
  X("Verifying Chip") \
  X("Verifying... ") \
  X("Version: 1.") \
  X("Writing") \
  X("Writing ") \
  X("Writing 1st rom") \
  X("Writing Bank 0x") \
  X("Writing CHR Data...")

#define UI_PAGE_29(X) \
  X("Writing EEPROM...") \
  X("Writing PRG Data...") \
  X("Writing finished") \
  X("Writing flash") \
  X("Writing flash MBC3/5") \
  X("Writing flash...") \
  X("Writing pack...") \
  X("Writing sram...") \
  X("Written successfully") \
  X("[+] ") \
  X("[Control] menu-cursor ") \
  X("[Menu] accepted choice=") \
  X("[Menu] returning choice=") \
  X("bramCheck: ") \
  X("bramSize(KB): ") \
  X("but needs ")

#define UI_PAGE_30(X) \
  X("for ") \
  X("header: ") \
  X("in Config.h.") \
  X("n64.txt missing") \
  X("protocol CRC error") \
  X("read timeout") \
  X("romType: 0x") \
  X("sectorSize not set") \
  X("sramBase: ") \
  X("sramEnd: ") \
  X("sramSize: ") \
  X("sramType: ")

#ifdef HW3
#define UI_PAGE_31(X) \
  X("GBA SD SPI restore failed") \
  X("GBA SD padding read failed") \
  X("GBA SD padding write failed") \
  X("GBA SD preallocate failed; disable option") \
  X("GBA SD preallocated length mismatch") \
  X("GBA SD preallocated write failed") \
  X("GBA SD prefetch write failed") \
  X("GBA SD sequential rewind failed") \
  X("GBA SD setup SPI restore failed") \
  X("N64 SD FASTCRC incomplete/close failed") \
  X("OSCR HW3") \
  X("SD FASTCRC pipeline write failed")
#else
#define UI_PAGE_31(X) \
  X("OSCR HW5")
#endif

#define UI_PAGES(X) \
  X( 0) X( 1) X( 2) X( 3) X( 4) X( 5) X( 6) X( 7) \
  X( 8) X( 9) X(10) X(11) X(12) X(13) X(14) X(15) \
  X(16) X(17) X(18) X(19) X(20) X(21) X(22) X(23) \
  X(24) X(25) X(26) X(27) X(28) X(29) X(30) X(31)

namespace PackedUi {
// Build the lookup index and the streams from the very same list. The
// compiler sees the keys, but only the packed bytes and 32 pointers ship.
#define UI_KEY(text) text,
#define UI_KEYS(i) { UI_PAGE_##i(UI_KEY) },
static constexpr const char* keys[][16] = { UI_PAGES(UI_KEYS) };
#undef UI_KEYS
#undef UI_KEY

constexpr unsigned missing = 512;
constexpr unsigned findKey(const char* s, unsigned page, unsigned lo = 0, unsigned hi = 16) {
  return lo == hi ? missing :
    !keys[page][(lo+hi)/2] || __builtin_strcmp(s, keys[page][(lo+hi)/2]) < 0
      ? findKey(s, page, lo, (lo+hi)/2) :
    __builtin_strcmp(s, keys[page][(lo+hi)/2]) > 0
      ? findKey(s, page, (lo+hi)/2+1, hi) : 16*page + (lo+hi)/2;
}
constexpr unsigned lookup(const char* s, unsigned page = 0) {
  return page == 32 ? missing : findKey(s, page) != missing ? findKey(s, page) : lookup(s, page+1);
}

// The type supplies the ninth bit without passing it at each call site.
enum class First : uint8_t {};
enum class Second : uint8_t {};
template<unsigned Bank> struct Entry;
template<> struct Entry<0> { using Type = First; };
template<> struct Entry<1> { using Type = Second; };
template<> struct Entry<2> { using Type = const PackedMessage*; };
template<unsigned I>
static inline __attribute__((always_inline)) typename Entry<I/256>::Type select(const PackedMessage*) {
  return static_cast<typename Entry<I/256>::Type>(uint8_t(I));
}
template<> inline __attribute__((always_inline)) const PackedMessage* select<missing>(const PackedMessage* p) {
  return p;
}

// Walk past a terminator, including suffixes that encode the trailing NUL.
constexpr unsigned advance(uint8_t c) {
  return !c ? 1 : c <= lastSuffix ? offsets[c] - offsets[c-1] : length(c);
}
constexpr unsigned streamBits(const uint8_t* p, unsigned n) {
  return n ? codes[*p].width + streamBits(p + advance(*p), n-advance(*p)) : 0;
}
constexpr uint8_t streamByte(const uint8_t* p, unsigned n, unsigned skip, uint8_t need = 8) {
  return !n ? 0 : skip >= codes[*p].width
    ? streamByte(p+advance(*p), n-advance(*p), skip-codes[*p].width, need)
    : (codes[*p].bits >> skip) |
        (codes[*p].width-skip < need
          ? streamByte(p+advance(*p), n-advance(*p), 0, need-(codes[*p].width-skip))
             << (codes[*p].width-skip) : 0);
}
template<unsigned N, unsigned... I>
constexpr Bytes<sizeof...(I)> stream(const Bytes<N>& tokens, Indices<I...>) {
  return {{streamByte(tokens.data, N, 8*I)...}};
}

#define UI_STRING(text) text "\0"
#define UI_BLOCK(i) \
  static constexpr char text##i[] = UI_PAGE_##i(UI_STRING); \
  static constexpr auto tokens##i = tokenize(text##i, Range<sizeof(text##i)-1>()); \
  static constexpr auto page##i PROGMEM = stream(tokens##i, \
      Range<(streamBits(tokens##i.data, sizeof(text##i)-1)+7)/8>());
UI_PAGES(UI_BLOCK)
#define UI_ADDRESS(i) page##i.data,
static const uint8_t* const pages[] PROGMEM = { UI_PAGES(UI_ADDRESS) };
#undef UI_BLOCK
#undef UI_STRING
#undef UI_ADDRESS
#undef UI_PAGES

}  // namespace PackedUi

#undef UI_PAGE_0
#undef UI_PAGE_1
#undef UI_PAGE_2
#undef UI_PAGE_3
#undef UI_PAGE_4
#undef UI_PAGE_5
#undef UI_PAGE_6
#undef UI_PAGE_7
#undef UI_PAGE_8
#undef UI_PAGE_9
#undef UI_PAGE_10
#undef UI_PAGE_11
#undef UI_PAGE_12
#undef UI_PAGE_13
#undef UI_PAGE_14
#undef UI_PAGE_15
#undef UI_PAGE_16
#undef UI_PAGE_17
#undef UI_PAGE_18
#undef UI_PAGE_19
#undef UI_PAGE_20
#undef UI_PAGE_21
#undef UI_PAGE_22
#undef UI_PAGE_23
#undef UI_PAGE_24
#undef UI_PAGE_25
#undef UI_PAGE_26
#undef UI_PAGE_27
#undef UI_PAGE_28
#undef UI_PAGE_29
#undef UI_PAGE_30
#undef UI_PAGE_31
