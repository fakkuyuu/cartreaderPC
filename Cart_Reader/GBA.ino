//******************************************
// GAME BOY ADVANCE MODULE
//******************************************
#ifdef ENABLE_GBX

#if OPTION_GBA_SD_CRC_MODE != 0
#include "GbaSdFastCrc.h"
bool readROM_GBA(uint32_t& fastRaw);
#else
void readROM_GBA();
#endif
#if OPTION_GBA_SD_CRC_MODE == 2
boolean compare_checksum_GBA(bool strict);
static bool gbaFastCrcSelected = false;
static const char gbaCrcMode[] PROGMEM = "CRC Mode";
static const char gbaCrcNormal[] PROGMEM = "NORMAL (readback)";
static const char gbaCrcFast[] PROGMEM = "FAST (no readback)";
static const char* const gbaCrcModes[] PROGMEM = { gbaCrcNormal, gbaCrcFast };
#else
boolean compare_checksum_GBA();
#endif

#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
#include "GbaSdSeqProbe.h"
#if OPTION_GBA_SD_SEQ_PROBE_INDEXED
#include "GbaSdSeqIndexedProbe.h"
#endif
#if OPTION_GBA_SD_WRITE_PREFETCH
#include "SdWritePrefetch.h"
#endif
#endif

/******************************************
   Menu
 *****************************************/
// GBA menu items

static const char gbaRomFolderFormat[] PROGMEM = "GBA/ROM/%s/%d";
static const char* const menuOptionsGBA[] PROGMEM = {
  FSTRING_READ_ROM, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, SharedFlashText::textForceSavetype, FSTRING_RESET
#if OPTION_GBA_SD_CRC_MODE == 2
  , gbaCrcMode
#endif
};

#if defined(ENABLE_FLASH)
// 369-in-1 menu items
static const char Menu369Item1[] PROGMEM = "Read 256MB";
static const char Menu369Item2[] PROGMEM = "Write 256MB";
static const char Menu369Item3[] PROGMEM = "Read Offset";
static const char Menu369Item4[] PROGMEM = "Write Offset";
static const char* const Options369GBA[] PROGMEM = { Menu369Item1, Menu369Item2, Menu369Item3, Menu369Item4, FSTRING_RESET };
#endif

// Rom menu
static const char* const romOptionsGBA[] PROGMEM = { SharedFlashText::text1MB, SharedFlashText::text2MB, SharedFlashText::text4MB, SharedFlashText::text8MB, SharedFlashText::text16MB, SharedFlashText::text32MB };

// Save menu
static const char GBASaveItem3[] PROGMEM = "256K SRAM/FRAM";
static const char GBASaveItem4[] PROGMEM = "512K SRAM/FRAM";
static const char* const saveOptionsGBA[] PROGMEM = { SharedFlashText::text4KEEPROM, SharedFlashText::text64KEEPROM, GBASaveItem3, GBASaveItem4, SharedFlashText::text512KFLASH, SharedFlashText::text1MFLASH };

static uint32_t flashBankSizeP30_GBA(bool skip) __attribute__((noinline));
static uint32_t flashBankSizeP30_GBA(bool skip) {
  if (skip) {
    println_Log(FS(SharedFlashText::textSkippingLast128Bytes));
    return 65408UL;
  }
  return 65536UL;
}

void writeFLASH_GBA(boolean browseFile, uint32_t flashSize, uint32_t pos, boolean isAtmel);
unsigned long verifyFLASH_GBA(uint32_t flashSize, uint32_t pos);
static unsigned long writeVerifySaveFlash_GBA(boolean browseFile, uint32_t flashSize,
                                             uint32_t pos, boolean isAtmel) __attribute__((noinline));
static unsigned long writeVerifySaveFlash_GBA(boolean browseFile, uint32_t flashSize,
                                             uint32_t pos, boolean isAtmel) {
  writeFLASH_GBA(browseFile, flashSize, pos, isAtmel);
  return verifyFLASH_GBA(flashSize, pos);
}

void gbaMenu() {
  // create menu with title and 5 options to choose from
  unsigned char mainMenu;
  // Copy menuOptions out of progmem
#if OPTION_GBA_SD_CRC_MODE == 2
  mainMenu = chooseFlashMenuOption(FS(SharedFlashText::textGBACartReader), menuOptionsGBA,
                                   PcLink::usingPcStorage() ? 5 : 6);
#else
  mainMenu = chooseFlashMenuOption(FS(SharedFlashText::textGBACartReader), menuOptionsGBA, 5);
#endif

  // wait for user choice to come back from the question box menu
  switch (mainMenu) {
    case 0:
      // Read rom
      if (cartSize == 0) {
        // create submenu with title and 4 options to choose from
        unsigned char GBARomMenu;
        // Copy menuOptions out of progmem
        GBARomMenu = chooseFlashMenuOption(FS(SharedFlashText::textSelectRomSizeShort), romOptionsGBA, 6);

        // wait for user choice to come back from the question box menu
        cartSize = 1u << GBARomMenu;
      }
      if (cartSize < 128)  // Don't multiply cartSize on second dump
        cartSize *= 0x100000;
      clearAndRootDirectory();
      sdHostBegin(1);
      {
      const bool fullProfile = OPTION_VERBOSE_PROFILE && PcLink::connected() && !PcLink::usingPcStorage();
      const uint32_t fullStarted = fullProfile ? micros() : 0;
#if OPTION_GBA_SD_CRC_MODE != 0
      uint32_t fastRaw = 0;
      const bool fastDone = readROM_GBA(fastRaw);
#else
      readROM_GBA();
#endif
      if (fullProfile) {
        const uint32_t elapsed = micros() - fullStarted;
        PcConsole.print(F("[GBA SD stage] readrom_end_us=")); PcConsole.println(elapsed);
      }
      changeToStorageRoot();
      if (!PcLink::usingPcStorage()) {
#if OPTION_GBA_SD_CRC_MODE == 1
        // A fixed FAST physical dump must never silently use NORMAL.
        if (!fastDone) print_FatalError(SD_SHARED_FLASH(gbaFastIncomplete));
        println_Msg(SD_SHARED_FLASH(fastNoReread));
        const bool headerOk = compare_checksum_GBA();
#elif OPTION_GBA_SD_CRC_MODE == 2
        if (fastDone) println_Msg(SD_SHARED_FLASH(fastNoReread));
        const bool headerOk = compare_checksum_GBA(fastDone);
#else
        compare_checksum_GBA();
#endif
        if (fullProfile) {
          const uint32_t elapsed = micros() - fullStarted;
          PcConsole.print(F("[GBA SD stage] checksum_end_us=")); PcConsole.println(elapsed);
        }
#if OPTION_GBA_SD_CRC_MODE == 1
        if (headerOk) compareCRCWithSource("gba.txt", fastRaw, 1, 0, true);
#elif OPTION_GBA_SD_CRC_MODE == 2
        if (fastDone) {
          if (headerOk) compareCRCWithSource("gba.txt", fastRaw, 1, 0, true);
        } else {
          compareCRC("gba.txt", 0, 1, 0);
        }
#else
        compareCRC("gba.txt", 0, 1, 0);
#endif
      }
#ifdef ENABLE_GLOBAL_LOG
      {
        const bool profileLog = OPTION_VERBOSE_PROFILE && PcLink::connected() && !PcLink::usingPcStorage();
        const uint32_t logStarted = profileLog ? micros() : 0;
        save_log();
        if (profileLog) {
          const uint32_t logUs = micros() - logStarted;
          PcConsole.print(F("[GBA SD log us] save=")); PcConsole.println(logUs);
        }
      }
#endif
      if (fullProfile) {
        const uint32_t fullUs = micros() - fullStarted;
        PcConsole.print(F("[GBA SD total] elapsed_us=")); PcConsole.println(fullUs);
      }
      }
      // Prints string out of the common strings array either with or without newline
      sdHostFinish();
      promptAndWaitForButton();
      break;

    case 1:
      // Read save
      sdHostBegin(2);
      clearAndRootDirectory();
      {
        const uint32_t startedAt = PcLink::hostTime();
        const byte detectedSaveType = getSaveType();
        switch (detectedSaveType) {
          case 1:
          case 2:
            readEeprom_GBA(detectedSaveType == 1 ? 4 : 64);
            break;

          case 3:
          case 6:
            // 256K/512K SRAM/FRAM
            readSRAM_GBA(1, detectedSaveType == 3 ? 32768UL : 65536UL, 0);
            break;

          case 4:
            // 512K FLASH
            readFLASH_GBA(1, 65536, 0, true);
            break;

          case 5:
            // 1M FLASH (divided into two banks)
            switchBank_GBA(0x0);
            setROM_GBA();
            readFLASH_GBA(1, 65536, 0, false);
            switchBank_GBA(0x1);
            setROM_GBA();
            readFLASH_GBA(0, 65536, 65536, true);
            break;


        }
        setROM_GBA();
        if (detectedSaveType >= 1 && detectedSaveType <= 6)
          finishDbSaveLog(startedAt);
      }
      sdHostFinish();
      blankLineAndWaitForButton();
      break;

    case 2:
      // Write save
      clearAndRootDirectory();
      {
      const byte detectedWriteSaveType = getSaveType();
      if (detectedWriteSaveType == 4 || detectedWriteSaveType == 5) {
        idFlash_GBA();
        resetFLASH_GBA();
      }
      switch (detectedWriteSaveType) {
        case 1:
        case 2: {
          const byte size = detectedWriteSaveType == 1 ? 4 : 64;
          writeEeprom_GBA(size);
          verifyEEP_GBA(size);
          if (detectedWriteSaveType == 1)
            setROM_GBA();
          break;
        }

        case 3:
        case 6: {
          const uint32_t size = detectedWriteSaveType == 3 ? 32768UL : 65536UL;
          writeSRAM_GBA(1, size, 0);
          verifySRAM_GBA(size, 0);
          break;
        }

        case 4:
          // 512K FLASH

          if (flashid == 0x1F3D) {
            printFlashTypeAndWait(F("Atmel AT29LV512"));
          } else if (flashid == 0xBFD4) {
            printFlashTypeAndWait(F("SST 39VF512"));
          } else if (flashid == 0xC21C) {
            printFlashTypeAndWait(F("Macronix MX29L512"));
          } else if (flashid == 0x321B) {
            printFlashTypeAndWait(F("Panasonic MN63F805MNP"));
          } else {
            printFlashTypeAndWait(FS(SharedFlashText::textUnknown));
            //print_FatalError(FSTRING_EMPTY);
          }

          if (flashid == 0x1F3D) {  // Atmel
            writeVerifySaveFlash_GBA(1, 65536, 0, 1);
          } else {
            eraseFLASH_GBA();
            const uint32_t bankSize = flashBankSizeP30_GBA(strcmp_P(cartID, PSTR("PEAJ")) == 0);
            if (blankcheckFLASH_GBA(bankSize)) {
              writeVerifySaveFlash_GBA(1, bankSize, 0, 0);
            }
          }
          break;

        case 5:
          // 1M FLASH

          if (flashid == 0xC209) {
            printFlashTypeAndWait(F("Macronix MX29L010"));
          } else if (flashid == 0x6213) {
            printFlashTypeAndWait(F("SANYO LE26FV10N1TS"));
          } else {
            printFlashTypeAndWait(FS(SharedFlashText::textUnknown));
            //print_FatalError(FSTRING_EMPTY);
          }

          eraseFLASH_GBA();
          // 131072 bytes are divided into two 65536 byte banks
          for (byte bank = 0; bank < 2; bank++) {
            switchBank_GBA(bank);
            setROM_GBA();
            // Card e-Reader+ does not allow access to last 128 bytes of a bank
            const uint32_t bankSize = flashBankSizeP30_GBA(strncmp_P(cartID, PSTR("PSA"), 3) == 0 && (cartID[3] == 'E' || cartID[3] == 'J') && cartID[4] == 0);
            if (!blankcheckFLASH_GBA(bankSize))
              break;
            if (writeVerifySaveFlash_GBA(!bank, bankSize, bank ? 65536 : 0, 0))
              break;
          }
          break;


      }
      }
      setROM_GBA();
      blankLineAndWaitForButton();
      break;

    case 3:
      display_Clear();
      saveType = 0;
      saveType = getSaveType();
      display_Clear();
      break;

    case 4:
      resetArduino();
      break;
#if OPTION_GBA_SD_CRC_MODE == 2
    case 5:
      if (!PcLink::usingPcStorage()) {
        const uint8_t selected = chooseFlashMenuOption(
            gbaFastCrcSelected ? F("GBA CRC: FAST") : F("GBA CRC: NORMAL"),
            gbaCrcModes, 2);
        if (selected < 2) {
          gbaFastCrcSelected = selected == 1;
          PcConsole.println(gbaFastCrcSelected ? F("[GBA SD CRC mode] FAST (no readback)") :
                                               F("[GBA SD CRC mode] NORMAL (readback)"));
        }
      }
      break;
#endif
  }
}

#if defined(ENABLE_FLASH)
// Flash GBA Repro
void GBAReproMenu() {
  setup_GBA_Repro();

  flashRepro_GBA(0);
  blankLineAndWaitForButton();
  resetArduino();
}

// Read/Write GBA 369-in-1 Repro
void repro369in1Menu() {
  setup_GBA_Repro();

  println_Msg(F("WARNING!!!"));
  printBlankLine();
  println_Msg(F("This will overwrite SRAM"));
  printBlankLine();
  println_Msg(F("(Ignore if no battery)"));
  blankLineAndWaitForButton();

  // create menu with title and 5 options to choose from
  unsigned char menu369;
  // Copy menuOptions out of progmem
  menu369 = chooseFlashMenuOption(F("369-in-1 Multicart"), Options369GBA, 5);

  // wait for user choice to come back from the question box menu
  switch (menu369) {
    case 0:
      clearAndRootDirectory();
      read369in1(0, 0);
      break;

    case 1:
      clearAndRootDirectory();
      flashRepro_GBA(0);
      break;

    case 2:
      clearAndRootDirectory();
      read369in1(selectBlockNumber(1), selectBlockNumber(0));
      break;

    case 3:
      clearAndRootDirectory();
      flashRepro_GBA(1);
      break;

    case 4:
      resetArduino();
      break;
  }
  promptAndResetArduino();
}
#endif

/******************************************
   Setup
 *****************************************/
void setup_GBA() {
  // Request 3.3V
  setVoltage(VOLTS_SET_3V3);

  setROM_GBA();

  // Get cart info
  getCartInfo_GBA();
  // Print start page
  showCartIdentityAndSizeLabel();
  if (cartSize == 0)
    println_Msg(FS(SharedFlashText::textUnknown));
  else {
    showReproCartSizeMb();
  }
  print_Msg(FS(SharedFlashText::textSaveType));
  static const char save256KSram[] PROGMEM = "256K SRAM";
  static const char* const saveLabels[] PROGMEM = {
    SharedFlashText::textNoneUnknown, SharedFlashText::text4KEEPROM,
    SharedFlashText::text64KEEPROM, save256KSram, SharedFlashText::text512KFLASH, SharedFlashText::text1MFLASH
  };
  if (saveType < sizeof(saveLabels) / sizeof(saveLabels[0]))
    println_Msg(FS((const char*)pgm_read_ptr(&saveLabels[saveType])));
  print_Msg(F("Header Checksum: "));
  println_Msg(checksumStr);

  // Wait for user input
  println_Msg("");
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

#if defined(ENABLE_FLASH)
void setup_GBA_Repro() {
  // Request 3.3V
  setVoltage(VOLTS_SET_3V3);
  setROM_GBA();
  display_Clear();
}
#endif

/******************************************
   Low level functions
*****************************************/
static byte getSaveType() {
  if (saveType == 0) {
    static const byte saveOptionsGBAType[] PROGMEM = { 1, 2, 3, 6, 4, 5 };
    // create submenu with title and 6 options to choose from
    unsigned char GBASaveMenu;
    // Copy menuOptions out of progmem
    GBASaveMenu = chooseFlashMenuOption(FS(SharedFlashText::textSelectSaveType), saveOptionsGBA, 6);
    // wait for user choice to come back from the question box menu
    saveType = pgm_read_byte(&saveOptionsGBAType[GBASaveMenu]);
  }
  return saveType;
}

static void printFlashTypeAndWait(const __FlashStringHelper* caption) {
  print_Msg(F("FLASH ID: "));
  println_Msg(flashid_str);
  printBlankLine();
  println_Msg(F("FLASH Type: "));
  println_Msg(caption);
  blankLineAndWaitForButton();
  clearAndUpdateDisplay();
}

void setROM_GBA() {
  // CS_SRAM(PH0)
  DDRH |= (1 << 0);
  PORTH |= (1 << 0);
  // CS_ROM(PH3)
  DDRH |= (1 << 3);
  PORTH |= (1 << 3);
  // WR(PH5)
  DDRH |= (1 << 5);
  PORTH |= (1 << 5);
  // RD(PH6)
  DDRH |= (1 << 6);
  PORTH |= (1 << 6);
  // AD0-AD7
  DDRF = 0xFF;
  // AD8-AD15
  DDRK = 0xFF;
  // AD16-AD23
  DDRC = 0xFF;
  // Wait
  delay(500);
}

word readWord_GBA(unsigned long myAddress) {
  // Set address/data ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  DDRC = 0xFF;

  // Divide address by two to get word addressing
  myAddress = myAddress >> 1;

  // Output address to address pins,
  PORTF = myAddress;
  PORTK = myAddress >> 8;
  PORTC = myAddress >> 16;

  // Pull CS(PH3) to LOW
  PORTH &= ~(1 << 3);

  // Set address/data ports to input
  PORTF = 0x0;
  PORTK = 0x0;
  DDRF = 0x0;
  DDRK = 0x0;

  // Pull RD(PH6) to LOW
  PORTH &= ~(1 << 6);

  // Delay here or read error with repro
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  word myWord = (PINK << 8) | PINF;

  // Switch RD(PH6) to HIGH
  PORTH |= (1 << 6);

  // Switch CS_ROM(PH3) to HIGH
  PORTH |= (1 << 3);

  return myWord;
}

void writeWord_GBA(unsigned long myAddress, word myWord) {
  // Set address/data ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  DDRC = 0xFF;

  // Divide address by two to get word addressing
  myAddress = myAddress >> 1;

  // Output address to address pins,
  PORTF = myAddress;
  PORTK = myAddress >> 8;
  PORTC = myAddress >> 16;

  // Pull CS(PH3) to LOW
  PORTH &= ~(1 << 3);

  __asm__("nop\n\t"
          "nop\n\t");

  // Output data
  PORTF = myWord & 0xFF;
  PORTK = myWord >> 8;

  // Pull WR(PH5) to LOW
  PORTH &= ~(1 << 5);

  __asm__("nop\n\t"
          "nop\n\t");

  // Switch WR(PH5) to HIGH
  PORTH |= (1 << 5);

  // Switch CS_ROM(PH3) to HIGH
  PORTH |= (1 << 3);
}

// This function swaps bit at positions p1 and p2 in an integer n
word swapBits(word n, word p1, word p2) {
  // Move p1'th to rightmost side
  word bit1 = (n >> p1) & 1;

  // Move p2'th to rightmost side
  word bit2 = (n >> p2) & 1;

  // XOR the two bits */
  word x = (bit1 ^ bit2);

  // Put the xor bit back to their original positions
  x = (x << p1) | (x << p2);

  // XOR 'x' with the original number so that the two sets are swapped
  word result = n ^ x;

  return result;
}

// Some repros have D0 and D1 switched
word readWord_GAB(unsigned long myAddress) {
  word tempWord = swapBits(readWord_GBA(myAddress), 0, 1);
  return tempWord;
}

void writeWord_GAB(unsigned long myAddress, word myWord) {
  writeWord_GBA(myAddress, swapBits(myWord, 0, 1));
}

byte readByte_GBA(uint16_t myAddress) {
  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  // Set data port to input
  DDRC = 0x0;

  // Output address to address pins,
  PORTF = myAddress;
  PORTK = myAddress >> 8;

  // Pull OE_SRAM(PH6) to LOW
  PORTH &= ~(1 << 6);
  // Pull CE_SRAM(PH0) to LOW
  PORTH &= ~(1 << 0);

  // Hold address for at least 25ns and wait 150ns before access
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read byte
  byte tempByte = PINC;

  // Pull CE_SRAM(PH0) HIGH
  PORTH |= (1 << 0);
  // Pull OE_SRAM(PH6) HIGH
  PORTH |= (1 << 6);

  return tempByte;
}

void writeByte_GBA(uint16_t myAddress, byte myData) {
  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  // Set data port to output
  DDRC = 0xFF;

  // Output address to address pins
  PORTF = myAddress;
  PORTK = myAddress >> 8;
  // Output data to data pins
  PORTC = myData;

  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Pull WE_SRAM(PH5) to LOW
  PORTH &= ~(1 << 5);
  // Pull CE_SRAM(PH0) to LOW
  PORTH &= ~(1 << 0);

  // Leave WR low for at least 60ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Pull CE_SRAM(PH0) HIGH
  PORTH |= (1 << 0);
  // Pull WE_SRAM(PH5) HIGH
  PORTH |= (1 << 5);

  // Leave WR high for at least 50ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

/******************************************
  GBA ROM Functions
*****************************************/
// Compute the checksum of rom header
// "header" must contain at least the rom's first 188 bytes
byte checksumHeader_GBA(const byte* header) {
  byte result = 0x00;
  for (byte n = 0xA0; n < 0xBD; n++) {
    result -= header[n];
  }
  return result - 0x19;
}

// Read info out of rom header
static void findGbaSaveInfoR83_GBA(char* cartID, char* saveTypeStr) __attribute__((noinline));
static void findGbaSaveInfoR83_GBA(char* cartID, char* saveTypeStr) {
  char tempStr[5];
  tempStr[4] = 0;
showSearchingDatabase();
display_Update();

//go to root
resetStorageDirectory();
if (myFile.open("gba.txt", O_READ)) {
  char gamename[100];
  bool entrySelected = false;
  if (myFile.isPc()) myFile.findRecord(1, cartID);

#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  dont_log = true;
#endif

  // Loop through file
  while (myFile.available()) {
    // Skip first line with name
    skip_line(&myFile);

    // Skip over the CRC checksum
    myFile.seekCur(9);

    // Read 4 bytes into String, do it one at a time so byte order doesn't get mixed up
    for (byte i = 0; i < 4; i++) {
      tempStr[i] = char(myFile.read());
    }

    // Check if string is a match
    if (strcmp(tempStr, cartID) == 0) {
      // Rewind to start of entry
      rewind_line(myFile);

      // Display database
      while (myFile.available()) {
        display_Clear();

        // Read game name
        get_line(gamename, &myFile, 96);

        // Skip over the CRC checksum
        myFile.seekCur(9);

        // Read 4 bytes into String, do it one at a time so byte order doesn't get mixed up
        for (byte i = 0; i < 4; i++) {
          tempStr[i] = char(myFile.read());
        }

        // Skip the , in the file
        myFile.seekCur(1);

        // Read the next ascii character and subtract 48 to convert to decimal
        cartSize = ((myFile.read() - 48) * 10) + (myFile.read() - 48);

        // Skip the , in the file
        myFile.seekCur(1);

        // Read save type into string
        get_line(saveTypeStr, &myFile, 14);

        // skip third empty line
        skip_line(&myFile);

        // Print current database entry
        println_Msg(gamename);
        print_Msg(FS(FSTRING_SERIAL));
        println_Msg(tempStr);
        printRomSizeLabel();
        showReproCartSizeMb();
        print_Msg(F("Save Lib: "));
        println_Msg(saveTypeStr);

        printInstructions();

        uint8_t b = 0;
        while (1) {
          // Check button input
          b = standaloneCandidate(2) ? 3 : checkButton();

          // Next
          if (b == 1) {
            // Break out of loop to read next entry
            break;
          }

          // Previous
          else if (b == 2) {
            rewind_line(myFile, 6);
            break;
          }

          // Selection made
          else if (b == 3) {
            // Mark the selection and unwind both database loops before
            // closing the file.  Closing here only exited the innermost
            // button loop; the PC-backed FsFile could then be queried
            // again with an invalid handle and leave the display blank.
            if (strcmp(tempStr, cartID) == 0)
              setDbSaveTitle(gamename);
            entrySelected = true;
            break;
          }
        }
        if (entrySelected)
          break;
      }
    }
    // If no match advance and try again
    else {
      // skip rest of line
      skip_line(&myFile);
      // skip third empty line
      skip_line(&myFile);
    }
    if (entrySelected)
      break;
  }
  // Close the file:
  closeCurrentFile();

#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
} else {
  print_FatalError(F("GBA.txt missing"));
}


}

void getCartInfo_GBA() {
  dbSaveTitle[0] = '\0';
  char saveTypeStr[14];

  // Read Header into array
  for (int currWord = 0; currWord < 192; currWord += 2) {
    word tempWord = readWord_GBA(currWord);

    sdBuffer[currWord] = tempWord & 0xFF;
    sdBuffer[currWord + 1] = (tempWord >> 8) & 0xFF;
  }

  // Compare Nintendo logo against known checksum, 156 bytes starting at 0x04
  word logoChecksum = 0;
  for (int currByte = 0x4; currByte < 0xA0; currByte++) {
    logoChecksum += sdBuffer[currByte];
  }

  if (logoChecksum != 0x4B1B) {
    display_Clear();
    print_Error(F("CARTRIDGE ERROR"));
    strcpy(romName, "ERROR");
    showHeaderRetryPrompt();
    println_Msg(FS(SharedFlashText::textIgnoreOrPowercycle));
    println_Msg(FS(SharedFlashText::textToTryAgain));
    updateDisplayAndWait();
  } else {

    // cart not in list
    cartSize = 0;
    saveType = 0;

    // Get cart ID
    memcpy(cartID, sdBuffer + 0xAC, 4);
    if (!cartID[0])
      memset(cartID, '0', 4);

    findGbaSaveInfoR83_GBA(cartID, saveTypeStr);

    // Get name
    buildRomName(romName, &sdBuffer[0xA0], 12);

    if (strcmp("", romName) == 0) {
      setUnknownPrefixR49(romName);
    }

    // Get ROM version
    romVersion = sdBuffer[0xBC];

    // Calculate Checksum
    byte calcChecksum = checksumHeader_GBA(sdBuffer);

    // Convert checksum from header into string
    // (used in compare_checksum_GBA... it should just exchange an integer
    // instead)
    formatFixedHex(checksumStr, sdBuffer[0xBD], 2);

    // Compare checksum
    if (sdBuffer[0xBD] != calcChecksum) {
      char calcChecksumStr[3];
      display_Clear();
      print_Msg(FS(SharedFlashText::textResult));
      // Turn into string
      formatFixedHex(calcChecksumStr, calcChecksum, 2);
      println_Msg(calcChecksumStr);
      print_Error(FS(SharedFlashText::textChecksumError));
      blankLineAndWaitForButton();
    }

    /* Convert saveTypeStr to saveType
      Save types in ROM
      EEPROM_Vnnn    EEPROM 512 bytes or 8 Kbytes (4Kbit or 64Kbit)
      SRAM_Vnnn      SRAM 32 Kbytes (256Kbit)
      SRAM_F_Vnnn    FRAM 32 Kbytes (256Kbit)
      FLASH_Vnnn     FLASH 64 Kbytes (512Kbit) (ID used in older files)
      FLASH512_Vnnn  FLASH 64 Kbytes (512Kbit) (ID used in newer files)
      FLASH1M_Vnnn   FLASH 128 Kbytes (1Mbit)

      Save types in Cart Reader Code
      0 = Unknown or no save
      1 = 4K EEPROM
      2 = 64K EEPROM
      3 = 256K SRAM
      4 = 512K FLASH
      5 = 1M FLASH
      6 = 512K SRAM
    */

    if (saveTypeStr[0] == 'N') {
      saveType = 0;
    } else if (saveTypeStr[0] == 'E') {
      // Test if 4kbit or 64kbit EEPROM

      // Disable interrupts for more uniform clock pulses
      noInterrupts();
      // Fill sd Buffer
      readBlock_EEP(0, 64);
      interrupts();
      delay(1000);
      // Enable ROM again
      setROM_GBA();

      // A small EEPROM repeats its eight-byte page throughout this sample.
      saveType = memcmp(sdBuffer, sdBuffer + 8, 512 - 8) == 0 ? 1 : 2;
    } else if (saveTypeStr[0] == 'S') {
      saveType = 3;
    } else if ((saveTypeStr[0] == 'F') && (saveTypeStr[5] == '1')) {
      saveType = 5;
    } else if (saveTypeStr[0] == 'F') {
      saveType = 4;
    }
  }
}

// Read one aligned 512-byte block. Keep a complete CS/RD transaction for
// every word, including the original four RD wait NOPs. Only address
// arithmetic and per-word function calls are removed. AVR is little-endian.
static void readRomBlock_GBA(uint32_t byteAddress) {
  uint32_t wordAddress=byteAddress >> 1;
  const uint8_t* addressBytes=(const uint8_t*)&wordAddress;
  const uint8_t mid=addressBytes[1], high=addressBytes[2];
  uint8_t* output=sdBuffer;
  for(uint16_t low=0;low<256;low++) {
    DDRF=0xFF;
    DDRK=0xFF;
    DDRC=0xFF;
    PORTF=(uint8_t)low;
    PORTK=mid;
    PORTC=high;
    PORTH &= ~(1 << 3);
    PORTF=0;
    PORTK=0;
    DDRF=0;
    DDRK=0;
    PORTH &= ~(1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    uint8_t upper=PINK;
    uint8_t lower=PINF;
    PORTH |= (1 << 6);
    PORTH |= (1 << 3);
    *output++=lower;
    *output++=upper;
  }
}

#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
#if OPTION_GBA_SD_SEQ_PROBE_INDEXED
// Identical random GPIO transaction to readWord_GBA, but the upper word
// address bytes are computed only once per aligned 512-byte probe block.
static inline __attribute__((always_inline)) uint16_t readWordIndexedSd_GBA(
    uint8_t low, uint8_t mid, uint8_t high) {
  DDRF=0xFF;
  DDRK=0xFF;
  DDRC=0xFF;
  PORTF=low;
  PORTK=mid;
  PORTC=high;
  PORTH &= ~(1 << 3);
  PORTF=0;
  PORTK=0;
  DDRF=0;
  DDRK=0;
  PORTH &= ~(1 << 6);
  __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
  const uint8_t upper=PINK;
  const uint8_t lower=PINF;
  PORTH |= (1 << 6);
  PORTH |= (1 << 3);
  return uint16_t(lower) | (uint16_t(upper) << 8);
}
#endif
// Physical SD experiment: latch the aligned word address once per 512 B.
// Both RD low and RD high retain at least four explicit wait cycles;
// do not cross a 128 KiB boundary or change the random reader.
static void readRomBlockSeq_GBA(uint32_t byteAddress, uint8_t* output) {
  const uint32_t wordAddress = byteAddress >> 1;
  DDRF=0xFF;
  DDRK=0xFF;
  DDRC=0xFF;
  PORTF=uint8_t(wordAddress);
  PORTK=uint8_t(wordAddress >> 8);
  PORTC=uint8_t(wordAddress >> 16);
  PORTH &= ~(1 << 3);
  PORTF=0;
  PORTK=0;
  DDRF=0;
  DDRK=0;
  uint8_t remaining=0;  // unsigned wrap: exactly 256 words
  do {
    PORTH &= ~(1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    const uint8_t upper=PINK;
    const uint8_t lower=PINF;
    PORTH |= (1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    *output++=lower;
    *output++=upper;
  } while (--remaining);
  PORTH |= (1 << 3);
}
#if OPTION_GBA_SD_WRITE_PREFETCH
// HW3 cartridge bus and hardware SPI use disjoint GPIO. Keep the same
// address latch and RD delays as the phase 9 reader, never cross 128 KiB.
struct GbaSdWriteBus {
  inline __attribute__((always_inline)) void begin(uint32_t byteAddress) {
    const uint32_t wordAddress = byteAddress >> 1;
    DDRF=0xFF;
    DDRK=0xFF;
    DDRC=0xFF;
    PORTF=uint8_t(wordAddress);
    PORTK=uint8_t(wordAddress >> 8);
    PORTC=uint8_t(wordAddress >> 16);
    PORTH &= ~(1 << 3);
    PORTF=0;
    PORTK=0;
    DDRF=0;
    DDRK=0;
  }
  inline __attribute__((always_inline)) void start(uint8_t value) { SPDR=value; }
  inline __attribute__((always_inline)) void wait() {
    while (!(SPSR & _BV(SPIF))) {}
    (void)SPDR;
  }
  inline __attribute__((always_inline)) uint16_t readWord() {
    PORTH &= ~(1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    const uint8_t upper=PINK;
    const uint8_t lower=PINF;
    PORTH |= (1 << 6);
    return uint16_t(lower) | (uint16_t(upper) << 8);
  }
  inline __attribute__((always_inline)) void highDelay() {
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
  }
  inline __attribute__((always_inline)) void end() { PORTH |= (1 << 3); }
};
#if OPTION_GBA_SD_CRC_MODE != 1
#if OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM && OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR && OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR
// At most 65535 next-block prefetches in a 32 MiB GBA dump.
static uint16_t gbaSdEarlyPollBlocks = 0;
#endif
#endif
#if OPTION_GBA_SD_CRC_MODE != 0 && defined(__AVR_ATmega2560__)
// Speculative candidate: only accept if the driver reports exactly one
// matching send and a full 512-byte write. Never carry it across a rewind.
static uint32_t gbaFastCrcCandidate;
static void sendPrefetchFastCrcSd_GBA(const uint8_t* src, uint8_t* dst, uint32_t address) {
  GbaSdWriteBus bus;
  bus.begin(address);
#if OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL
  if (const uint32_t* table = PcLink::sdFastPrefetchRamTable())
    gbaFastCrcCandidate = gbaSdFastCrcRamSend512(src, dst, gbaFastCrcCandidate, table);
  else
#endif
    gbaFastCrcCandidate = gbaSdFastCrcSend512(src, dst, gbaFastCrcCandidate,
                                            PcLink::crc32FlashTable());
  bus.end();
}
#endif
#if OPTION_GBA_SD_CRC_MODE != 1
static void sendPrefetchSd_GBA(const uint8_t* src, uint8_t* dst, uint32_t address) {
  GbaSdWriteBus bus;
#if OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM
  bus.begin(address);
#if OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR
#if OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR
  if (gbaSdWriteBurst512AvrScheduled(src, dst)) ++gbaSdEarlyPollBlocks;
#else
  gbaSdWriteBurst512AvrFast(src, dst);
#endif
#else
  gbaSdWriteBurst512Avr(src, dst);
#endif
  bus.end();
#else
  gbaSdWriteBurst512(src, dst, address, bus);
#endif
}
#endif
#endif
#endif

// Cooperative prefetch: one complete transaction, with CS/RD released on return.
// Only used for PC ROM reads; the original block reader remains the fallback.
static uint8_t prefetchLowGBA, prefetchMidGBA, prefetchHighGBA;
// The normal dump reads the byte at 0x1FFFEFF, then overwrites the final
// 256 bytes (0x1FFFF00..0x1FFFFFF) with it. Cache that byte before 2M so
// retransmissions of the final block produce the same corrected payload.
static bool retryPaddingGBA = false;
static bool retryPaddingBlockGBA = false;
static uint8_t retryPaddingByteGBA = 0;
static inline __attribute__((always_inline)) uint16_t prefetchWordValueGBA() {
  DDRF=0xFF;
  DDRK=0xFF;
  DDRC=0xFF;
  const uint8_t low=prefetchLowGBA++;
  PORTF=low;
  PORTK=prefetchMidGBA;
  PORTC=prefetchHighGBA;
  PORTH &= ~(1 << 3);
  PORTF=0;
  PORTK=0;
  DDRF=0;
  DDRK=0;
  PORTH &= ~(1 << 6);
  __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
  uint8_t upper=PINK;
  uint8_t lower=PINF;
  PORTH |= (1 << 6);
  PORTH |= (1 << 3);
  if (retryPaddingBlockGBA && low >= 128) {
    // Low 128..255: replace BOTH bytes, including byte 0x1FFFFFF.
    lower=retryPaddingByteGBA;
    upper=lower;
  }
  return uint16_t(lower) | (uint16_t(upper) << 8);
}
// Keep the existing pointer-output callback for ordinary prefetch and
// all previously negotiated modes. The random-address GPIO sequence
// above is shared, including the four RD wait NOPs and padding rule.
void prefetchWordGBA(uint8_t* output) {
  const uint16_t value = prefetchWordValueGBA();
  output[0] = uint8_t(value);
  output[1] = uint8_t(value >> 8);
}
// Mode 38 direct call: return the two bytes in the AVR ABI registers
// instead of passing a stack address through an indirect call.
uint16_t readRetryWordValue_GBA() __attribute__((noinline));
uint16_t readRetryWordValue_GBA() {
  return prefetchWordValueGBA();
}
static void beginRetryBlock_GBA(uint32_t byteAddress) {
  const uint32_t wordAddress = byteAddress >> 1;
  prefetchLowGBA = (uint8_t)wordAddress;
  prefetchMidGBA = (uint8_t)(wordAddress >> 8);
  prefetchHighGBA = (uint8_t)(wordAddress >> 16);
  // Called once per <=512-byte chunk, even in 1024-byte 2M frames.
  retryPaddingBlockGBA = retryPaddingGBA && byteAddress >= 0x1FFFE00UL;
}

// Mode 33 repair only: one callback per 256-byte block, instead of 128
// indirect word calls. The original GPIO sequence and four RD wait NOPs
// are retained. CRC32 is over exactly the normal sender's corrected data.
static inline __attribute__((always_inline)) uint32_t repairCrc32Byte_GBA(
    uint32_t digest, uint8_t value, const uint32_t* table) {
  return (digest >> 8) ^ table[uint8_t(digest) ^ value];
}
static uint32_t __attribute__((noinline)) repairDigestRandom_GBA(uint32_t byteAddress, const uint32_t* table) {
  uint32_t digest = 0xffffffffUL;
  // With 256-byte aligned mode-33 blocks the only padded block is
  // 0x1FFFF00..0x1FFFFFF. Its original sender replaces both word bytes.
  if (retryPaddingGBA && byteAddress == 0x1FFFF00UL) {
    const uint8_t value = retryPaddingByteGBA;
    uint8_t wordsLeft = 128;
    do {
      digest = repairCrc32Byte_GBA(digest, value, table);
      digest = repairCrc32Byte_GBA(digest, value, table);
    } while (--wordsLeft);
    return ~digest;
  }
  const uint32_t wordAddress = byteAddress >> 1;
  uint8_t low = uint8_t(wordAddress);
  const uint8_t mid = uint8_t(wordAddress >> 8), high = uint8_t(wordAddress >> 16);
  uint8_t wordsLeft = 128;
  do {
    DDRF=0xFF;
    DDRK=0xFF;
    DDRC=0xFF;
    PORTF=low++;
    PORTK=mid;
    PORTC=high;
    PORTH &= ~(1 << 3);
    PORTF=0;
    PORTK=0;
    DDRF=0;
    DDRK=0;
    PORTH &= ~(1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    const uint8_t upper=PINK;
    const uint8_t lower=PINF;
    PORTH |= (1 << 6);
    PORTH |= (1 << 3);
    digest = repairCrc32Byte_GBA(digest, lower, table);
    digest = repairCrc32Byte_GBA(digest, upper, table);
  } while (--wordsLeft);
  return ~digest;
}

// Experimental mode-33 repair only. GBA mask ROM latches the initial
// address on CS falling and increments its word address on RD rising.
// Never cross the 128 KiB sequential boundary: every repair block is
// 256-byte aligned and exactly 128 words. Preserve the four RD wait NOPs.
// Leave the ordinary payload sender and standalone read path untouched.
static uint8_t repairSeqProbeGBA;
static uint16_t repairSeqBlocksGBA;
static bool repairSeqFallbackGBA;

// CS remains low and AD0..15 remain inputs throughout this helper.
// Read 64 consecutive words, returning the last word for a random-read
// cross-check after CS is released. No output pin changes during the burst.
static inline __attribute__((always_inline)) uint16_t repairSeq64_GBA(
    uint32_t& digest, const uint32_t* table) {
  uint8_t remaining = 64;
  uint8_t upper, lower;
  do {
    PORTH &= ~(1 << 6);
    __asm__ __volatile__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
    upper=PINK;
    lower=PINF;
    PORTH |= (1 << 6);
    digest = repairCrc32Byte_GBA(digest, lower, table);
    digest = repairCrc32Byte_GBA(digest, upper, table);
  } while (--remaining);
  return (uint16_t(upper) << 8) | lower;
}

static uint32_t repairDigestBlock_GBA(uint32_t byteAddress, const uint32_t* table) {
  // Preserve exact EEPROM-area padding and use random reads for the final
  // 512 bytes of a padded 32 MiB cartridge. On any incompatibility keep
  // the conservative random-read implementation for the rest of this dump.
  if (repairSeqFallbackGBA || (byteAddress & 255) ||
      (retryPaddingGBA && byteAddress >= 0x1FFFE00UL))
    return repairDigestRandom_GBA(byteAddress, table);

  const uint32_t wordAddress = byteAddress >> 1;
  DDRF=0xFF;
  DDRK=0xFF;
  DDRC=0xFF;
  PORTF=uint8_t(wordAddress);
  PORTK=uint8_t(wordAddress >> 8);
  PORTC=uint8_t(wordAddress >> 16);
  PORTH &= ~(1 << 3);
  PORTF=0;
  PORTK=0;
  DDRF=0;
  DDRK=0;

  uint32_t digest = 0xffffffffUL;
  const uint16_t middle = repairSeq64_GBA(digest, table);
  const uint16_t last = repairSeq64_GBA(digest, table);
  PORTH |= (1 << 3);
  digest = ~digest;

  // Re-latch the two sample addresses with the known random reader. A
  // cartridge without reliable auto-increment must not use this path.
  if (readWord_GBA(byteAddress + 126) != middle ||
      readWord_GBA(byteAddress + 254) != last) {
    repairSeqFallbackGBA = true;
    return repairDigestRandom_GBA(byteAddress, table);
  }

  // The first four eligible queried blocks also get a complete reference
  // digest. Always return the reference result on a failed probe.
  // Subsequent replies still need the original host CRC16 and independent
  // CRC32 checks; an unconfirmed block falls back to full retransmission.
  if (repairSeqProbeGBA < 4) {
    ++repairSeqProbeGBA;
    const uint32_t reference = repairDigestRandom_GBA(byteAddress, table);
    if (reference != digest) {
      repairSeqFallbackGBA = true;
      return reference;
    }
  }
  if (OPTION_VERBOSE_PROFILE) ++repairSeqBlocksGBA;
  return digest;
}

// GBA ROM-only folder handling. Keep the global log timestamp from
// createFolder(), but stop before opening a ROM if mkdir/chdir fails.
static void __attribute__((noinline)) createRomFile_GBA() {
  const bool connectedSd = PcLink::connected() && !PcLink::usingPcStorage();
  const bool setupProfile = OPTION_VERBOSE_PROFILE && connectedSd;
  const uint32_t setupStarted = setupProfile ? micros() : 0;
  setOutputFileName(romName, "gba");
  EEPROM_readAnything(0, foldern);
  // The fixed directory components stay in flash, not AVR SRAM.
  const int pathLength = snprintf_P(folder, sizeof(folder),
                                    gbaRomFolderFormat, romName, foldern);
  if (pathLength < 0 || pathLength >= (int)sizeof(folder)) {
    print_FatalError(F("GBA ROM path too long"));
  }
#ifdef ENABLE_GLOBAL_LOG
  logRomDumpStart();
#endif
#if OPTION_VERBOSE_PROFILE && OPTION_GBA_SD_SETUP_DETAIL_PROFILE
  const uint32_t pathFinished = setupProfile ? micros() : 0;
#endif
  bool allowDedicated = false;
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SETUP_DEDICATED
  allowDedicated = !PcLink::usingPcStorage();
#endif
#if OPTION_VERBOSE_PROFILE && OPTION_GBA_SD_SETUP_DETAIL_PROFILE
  SdDumpDirReport dirReport;
  const SdDumpDirStatus status = sdPrepareDumpDirectory(sd, folder, allowDedicated,
      setupProfile, []() -> uint32_t { return micros(); }, dirReport);
#else
  const SdDumpDirStatus status = sdPrepareDumpDirectory(sd, folder, allowDedicated);
#endif
  if (status != SD_DUMP_DIR_OK) {
    if (status == SD_DUMP_DIR_RESTORE_FAILED)
      print_FatalError(F("GBA SD setup SPI restore failed"));
    else if (status == SD_DUMP_DIR_MKDIR_FAILED)
      print_FatalError(F("GBA ROM mkdir failed"));
    else
      print_FatalError(F("GBA ROM chdir failed"));
    return;
  }
#if OPTION_VERBOSE_PROFILE && OPTION_GBA_SD_SETUP_DETAIL_PROFILE
  const uint32_t dirFinished = setupProfile ? micros() : 0;
#endif
#if OPTION_GBA_SD_SETUP_FAST_UI
  printAndIncrementFolder(true, connectedSd);
#else
  printAndIncrementFolder(true);
#endif
  if (setupProfile) {
    const uint32_t uiFinished = micros();
    PcConsole.print(F("[GBA SD setup] before_open_us="));
#if OPTION_VERBOSE_PROFILE && OPTION_GBA_SD_SETUP_DETAIL_PROFILE
    PcConsole.print(uiFinished - setupStarted);
    PcConsole.print(F(" path_log_us=")); PcConsole.print(pathFinished - setupStarted);
    PcConsole.print(F(" mkdir_us=")); PcConsole.print(dirReport.mkdirUs);
    PcConsole.print(F(" chdir_us=")); PcConsole.print(dirReport.chdirUs);
    PcConsole.print(F(" ui_us=")); PcConsole.print(uiFinished - dirFinished);
    PcConsole.print(F(" switch_other_us=")); PcConsole.print(dirFinished - pathFinished - dirReport.mkdirUs - dirReport.chdirUs);
    PcConsole.print(SD_SHARED_FLASH(dedicated)); PcConsole.println(dirReport.dedicated);
#else
    PcConsole.println(uiFinished - setupStarted);
#endif
  }
  // The native working directory is known because chdir succeeded above.
  // Avoid traversing the entire root path again when opening the ROM.
#if OPTION_GBA_SD_SETUP_RELATIVE_OPEN
  if (!PcLink::usingPcStorage()) {
    if (!myFile.openPhysicalDumpFile(folder, fileName)) fatalSdError();
    return;
  }
#endif
  if (!openNamedOutputFile()) {
    fatalSdError();
  }
}

static void showRomPadding_GBA(byte value) __attribute__((noinline));
static void showRomPadding_GBA(byte value) {
  char message[sizeof("Fixing ROM padding (0x00)")];
  sprintf_P(message, PSTR("Fixing ROM padding (0x%02X)"), static_cast<unsigned>(value));
  println_Msg(message);
}

// Dump ROM
#if OPTION_GBA_SD_CRC_MODE != 0
bool readROM_GBA(uint32_t& fastRaw) {
#else
void readROM_GBA() {
#endif
  createRomFile_GBA();
  const bool needsPadding = cartSize == 0x2000000 && (saveType == 1 || saveType == 2);
  if (needsPadding && myFile.isPc()) {
    // Match the normal dump's byte at 0x1FFFEFF (upper byte of this word).
    // Sample before entering the raw 2M protocol; no console I/O during it.
    uint8_t sample[2];
    beginRetryBlock_GBA(0x1FFFEFEUL);
    prefetchWordGBA(sample);
    retryPaddingByteGBA=sample[1];
    retryPaddingGBA=true;
  }
  repairSeqProbeGBA = 0;
  if (OPTION_VERBOSE_PROFILE) repairSeqBlocksGBA = 0;
  repairSeqFallbackGBA = false;
  const bool retrySucceeded=myFile.romRetry2M(cartSize, beginRetryBlock_GBA, prefetchWordGBA,
                                             false, false, repairDigestBlock_GBA);
  retryPaddingGBA=false;
  retryPaddingBlockGBA=false;
  if (retrySucceeded) {
    if (OPTION_VERBOSE_PROFILE && (repairSeqBlocksGBA || repairSeqFallbackGBA)) {
      PcConsole.print(F("[GBA 2M CRC32 repair] seq_blocks="));
      PcConsole.print(repairSeqBlocksGBA);
      PcConsole.print(F(" seq_probes="));
      PcConsole.print(repairSeqProbeGBA);
      PcConsole.print(F(" seq_fallback="));
      PcConsole.println(repairSeqFallbackGBA ? 1 : 0);
    }
    if (needsPadding) {
      showRomPadding_GBA(retryPaddingByteGBA);
    }
    closeCurrentFile();
#if OPTION_GBA_SD_CRC_MODE != 0
    return false;
#else
    return;
#endif
  }
  PcLink::profileBegin();

#if OPTION_GBA_SD_CRC_MODE != 0
#if OPTION_GBA_SD_CRC_MODE == 1
  const bool fastEnabled = !myFile.isPc() && !PcLink::usingPcStorage();
  if (fastEnabled && (!cartSize || (cartSize & 511UL)))
    print_FatalError(F("GBA FASTCRC unsupported size"));
#else
  const bool fastEnabled = gbaFastCrcSelected && !myFile.isPc() &&
      !PcLink::usingPcStorage() && cartSize && !(cartSize & 511UL);
#endif
  GbaSdFastCrcState fastCrc;
  fastCrc.reset();
  uint32_t fastFusedBlocks = 0;
  const uint32_t* fastTable = fastEnabled ? PcLink::crc32FlashTable() : nullptr;
  if (fastEnabled) sdHostCrcTable(false);
#if OPTION_GBA_SD_CRC_MODE == 2
  else if (gbaFastCrcSelected && !PcLink::usingPcStorage())
    PcConsole.println(F("[GBA SD FASTCRC] mode=NORMAL reason=unsupported_size"));
#endif
#endif

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = (uint32_t)(cartSize);
  startProgressBar(totalProgressBar);

  const bool usePrefetch=PcLink::usingPcStorage() && myFile.isPc()
                        && PcLink::streamBlockSize()==1024;
  bool prefetched=false;
  uint16_t prefetchedBlocks=0;

#if defined(HW3) && !defined(ENABLE_LCD)
  // HW3's OLED is I2C. HW4/HW5 use a hardware-SPI LCD and must keep
  // shared mode while their normal progress display is active.
  // Only the physical GBA ROM writer is changed in this experiment.
  bool restoreSharedSpi = false;
  if (!myFile.isPc() && !PcLink::usingPcStorage()) {
    const bool alreadyDedicated = sd.physicalDedicatedSpi();
    if (!alreadyDedicated)
      restoreSharedSpi = sd.setPhysicalDedicatedSpi(true);
#if OPTION_VERBOSE_PROFILE
    PcConsole.print(F("[GBA SD SPI] dedicated="));
    PcConsole.println((alreadyDedicated || restoreSharedSpi) ? 1 : 0);
#endif
  }
#endif

#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
#if OPTION_GBA_SD_CRC_MODE == 1
  // Fixed FAST: this path is physical SD only and the size was validated.
  // The PC fallback never enters it, so the normal AVR writer is dead code.
  bool seqActive = fastEnabled && sd.physicalDedicatedSpi();
#else
  bool seqActive = !myFile.isPc() && !PcLink::usingPcStorage() &&
                   sd.physicalDedicatedSpi() && !(cartSize & 511UL);
#endif
  const bool seqAttempted = seqActive;
  uint32_t seqBlocks = 0;
  uint16_t seqFullProbes = 0;
  uint8_t* seqData = sdBuffer;
#if OPTION_GBA_SD_PREALLOCATE
  GbaSdPreallocStatus preallocStatus = GBA_SD_PREALLOC_SKIP;
  uint32_t preallocUs = 0;
  if (seqActive) {
    const uint32_t started = OPTION_VERBOSE_PROFILE ? micros() : 0;
    preallocStatus = myFile.preallocatePhysicalRom(cartSize);
    if (OPTION_VERBOSE_PROFILE) preallocUs = micros() - started;
    if (preallocStatus == GBA_SD_PREALLOC_FAILED)
      print_FatalError(F("GBA SD preallocate failed; disable option"));
  }
  const bool preallocated = preallocStatus == GBA_SD_PREALLOC_READY;
#endif
#if OPTION_GBA_SD_WRITE_PREFETCH
  uint8_t* extra = nullptr;
  if (seqActive) {
#if OPTION_GBA_SD_CRC_MODE != 0
    extra = PcLink::acquireSdFastPrefetch(fastEnabled && OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL,
                                        OPTION_SD_FASTCRC_BORROW_PC_BUFFER);
    if (fastEnabled) sdHostCrcTable(PcLink::sdFastPrefetchRamTable() != nullptr);
#else
    extra = PcLink::acquireSdFastPrefetch(false, false);
#endif
  }
  const bool sdPrefetchEnabled = extra != nullptr;
  bool sdPrefetched = false;
  uint32_t sdPrefetchBlocks = 0, sdPrefetchMisses = 0;
#if OPTION_GBA_SD_CRC_MODE != 1
#if OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM && OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR && OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR
  gbaSdEarlyPollBlocks = 0;
#endif
#endif
#endif
#endif

  // Read rom
  for (unsigned long myAddress = 0; myAddress < cartSize;) {
    // Blink led
    if (myAddress % 16384 == 0)
      blinkLED();

    uint32_t readStart=PcLink::profileReadStart();
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
    if (seqActive) {
#if OPTION_GBA_SD_WRITE_PREFETCH
      if (!sdPrefetched)
#endif
        readRomBlockSeq_GBA(myAddress, seqData);
      const bool fullProbe = gbaSdSeqFullProbe(myAddress);
#if OPTION_GBA_SD_SEQ_PROBE_INDEXED
      const uint32_t wordAddress = myAddress >> 1;
      const uint8_t mid = uint8_t(wordAddress >> 8), high = uint8_t(wordAddress >> 16);
      const bool verified = !(myAddress & 511UL) &&
          gbaSdSeqVerifyIndexed(seqData, fullProbe, [mid, high](uint8_t low) {
            return readWordIndexedSd_GBA(low, mid, high);
          });
#else
      const bool verified = gbaSdSeqVerify(seqData, myAddress, fullProbe, readWord_GBA);
#endif
      if (!verified) {
        // Never keep earlier sampled blocks after detecting incompatibility.
        // Rewrite the entire file using only the original random reader.
        PcLink::profileReadEnd(readStart);
        seqActive = false;
#if OPTION_GBA_SD_WRITE_PREFETCH
        sd.finishPhysicalWritePrefetch(0);
        PcLink::releaseSdFastPrefetch(extra);
        extra = nullptr;
#if OPTION_GBA_SD_CRC_MODE != 0
        if (fastEnabled) sdHostCrcTable(false);
#endif
        sdPrefetched = false;
#endif
        seqData = sdBuffer;
        PcConsole.print(F("[GBA SD seq] mismatch_address="));
        PcConsole.println(myAddress);
        if (!myFile.seek(0)) {
          print_FatalError(F("GBA SD sequential rewind failed"));
        }
        myAddress = 0;
#if OPTION_GBA_SD_CRC_MODE != 0
        if (fastEnabled) {
          fastCrc.reset();
          fastFusedBlocks = 0;
        }
#endif
        processedProgressBar = 0;
        startProgressBar(totalProgressBar);
        continue;
      }
      if (OPTION_VERBOSE_PROFILE) {
        ++seqBlocks;
        if (fullProbe) ++seqFullProbes;
      }
    } else
#endif
    if(!prefetched) readRomBlock_GBA(myAddress);
    prefetched=false;
    PcLink::profileReadEnd(readStart);

#if OPTION_GBA_SD_CRC_MODE != 0
    uint8_t* fastData = sdBuffer;
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
    if (seqActive) fastData = seqData;
#endif
    bool fastFused = false;
    if (fastEnabled && !fastCrc.prepare(fastData, myAddress, cartSize, needsPadding))
      print_FatalError(F("GBA FASTCRC block order"));
#endif

    // Write to SD
    // A 1024-byte frame is emitted on every second 512-byte write. Read the
    // next block while that frame drains; the last write has no next block.
    bool tryPrefetch=usePrefetch && (myAddress & 512UL) && myAddress+512<cartSize;
    if(tryPrefetch) {
      uint32_t nextWord=(myAddress+512)>>1;
      prefetchLowGBA=0;
      prefetchMidGBA=(uint8_t)(nextWord>>8);
      prefetchHighGBA=(uint8_t)(nextWord>>16);
      PcLink::preparePrefetch(prefetchWordGBA);
    }
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_WRITE_PREFETCH
    if (seqActive && extra) {
      // The driver only arms for the exact source pointer and full sector.
      // Ping-pong buffers: never write into storage still owned by SdFat.
      uint8_t* next = seqData == sdBuffer ? extra : sdBuffer;
      const bool more = myAddress + 512UL < cartSize;
#if OPTION_GBA_SD_CRC_MODE == 1
      if (more) {
        gbaFastCrcCandidate = fastCrc.raw;
        sd.preparePhysicalWritePrefetch(seqData, next, myAddress + 512UL, sendPrefetchFastCrcSd_GBA, OPTION_SD_FASTCRC_TIGHT);
      }
#elif OPTION_GBA_SD_CRC_MODE == 2
      if (more) {
#if defined(__AVR_ATmega2560__)
        if (fastEnabled) {
          gbaFastCrcCandidate = fastCrc.raw;
          sd.preparePhysicalWritePrefetch(seqData, next, myAddress + 512UL, sendPrefetchFastCrcSd_GBA, OPTION_SD_FASTCRC_TIGHT);
        } else
#endif
          sd.preparePhysicalWritePrefetch(seqData, next, myAddress + 512UL, sendPrefetchSd_GBA);
      }
#else
      if (more) sd.preparePhysicalWritePrefetch(seqData, next, myAddress + 512UL, sendPrefetchSd_GBA);
#endif
      const size_t written = myFile.write(seqData, 512);
      sdPrefetched = sd.finishPhysicalWritePrefetch(written);
      if (written != 512) {
        PcLink::releaseSdFastPrefetch(extra);
        print_FatalError(F("GBA SD prefetch write failed"));
      }
#if OPTION_GBA_SD_CRC_MODE == 1
      fastFused = more && sdPrefetched;
#elif OPTION_GBA_SD_CRC_MODE == 2
#if defined(__AVR_ATmega2560__)
      fastFused = fastEnabled && more && sdPrefetched;
#endif
#endif
      if (more) {
        if (OPTION_VERBOSE_PROFILE) {
          if (sdPrefetched) ++sdPrefetchBlocks;
          else ++sdPrefetchMisses;
        }
        seqData = next;
      }
    } else
#endif
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_PREALLOCATE
    if (preallocated) {
      if (myFile.write(sdBuffer, 512) != 512)
        print_FatalError(F("GBA SD preallocated write failed"));
    } else
#endif
#if OPTION_GBA_SD_CRC_MODE != 0
    if (fastEnabled) {
      if (myFile.write(sdBuffer, 512) != 512)
        print_FatalError(F("GBA FASTCRC write failed"));
    } else
#endif
    writeSdBufferBlock();
#if OPTION_GBA_SD_CRC_MODE != 0
    if (fastEnabled) {
      // fastData is still the just-written source, not the next buffer.
      uint32_t nextRaw;
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_WRITE_PREFETCH && defined(__AVR_ATmega2560__)
      if (fastFused) {
        nextRaw = gbaFastCrcCandidate;
        if (OPTION_VERBOSE_PROFILE) ++fastFusedBlocks;
      } else
#endif
      {
        nextRaw = sdFastCrcUpdate512(fastData, fastCrc.raw, fastTable);
      }
      fastCrc.accept(nextRaw);
    }
    (void)fastFused;
#endif
    if(tryPrefetch) {
      // Consume before progress/LED console messages reuse PcLink::data.
      prefetched=PcLink::finishPrefetch(sdBuffer);
      if(OPTION_VERBOSE_PROFILE && prefetched) ++prefetchedBlocks;
    }

    processedProgressBar += 512;
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_COARSE_PROGRESS
    if (!seqActive || gbaSdProgressDue(processedProgressBar, totalProgressBar))
#endif
#if defined(HW3) && defined(ENABLE_OLED) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_SPARSE_PANEL
      draw_progressbar(processedProgressBar, totalProgressBar, true, seqActive);
#else
      draw_progressbar(processedProgressBar, totalProgressBar);
#endif
    myAddress += 512;
  }

#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_WRITE_PREFETCH
  // Disarm before freeing; padding, close and readback use the original buffer.
  sd.finishPhysicalWritePrefetch(0);
  PcLink::releaseSdFastPrefetch(extra);
#endif

#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_PREALLOCATE
  if (preallocated && (myFile.curPosition() != cartSize || myFile.fileSize() != cartSize))
    print_FatalError(F("GBA SD preallocated length mismatch"));
#endif

  // Fix unmapped ROM area of cartridges with 32 MB ROM + EEPROM save type
#if OPTION_GBA_SD_CRC_MODE != 0
  // FAST has already fixed the final block, after its original probe.
  if (fastEnabled && needsPadding) showRomPadding_GBA(fastCrc.paddingByte);
  if (!fastEnabled && needsPadding) {
#else
  if ((cartSize == 0x2000000) && ((saveType == 1) || (saveType == 2))) {
#endif
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_PREALLOCATE
    if (preallocated) {
      if (!myFile.seek(0x1FFFEFF) || myFile.read(sdBuffer, 1) != 1)
        print_FatalError(F("GBA SD padding read failed"));
    } else {
#endif
      myFile.seek(0x1FFFEFF);
      myFile.read(sdBuffer, 1);
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_PREALLOCATE
    }
#endif
    showRomPadding_GBA(sdBuffer[0]);
    memset(sdBuffer + 1, sdBuffer[0], 255);
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ && OPTION_GBA_SD_PREALLOCATE
    if (preallocated) {
      if (myFile.write(sdBuffer, 256) != 256 || myFile.curPosition() != cartSize ||
          myFile.fileSize() != cartSize)
        print_FatalError(F("GBA SD padding write failed"));
    } else
#endif
      myFile.write(sdBuffer, 256);
  }

  // Close/sync the ROM while the same SPI mode is still active.
#if OPTION_GBA_SD_CRC_MODE != 0
  bool fastValid = false;
  if (fastEnabled) {
    fastValid = fastCrc.closeComplete(myFile, cartSize);
  } else
#endif
    closeCurrentFile();
#if defined(HW3) && !defined(ENABLE_LCD)
  if (restoreSharedSpi) {
    if (!sd.setPhysicalDedicatedSpi(false)) {
      // Do not silently continue with an unknown bus state or approve a dump.
      print_FatalError(F("GBA SD SPI restore failed"));
#if OPTION_GBA_SD_CRC_MODE != 0
      return false;
#else
      return;
#endif
    }
#if OPTION_VERBOSE_PROFILE
    PcConsole.println(F("[GBA SD SPI] restored shared"));
#endif
  }
#endif
  PcLink::profileEnd();
#if OPTION_GBA_SD_CRC_MODE != 0
  if (fastEnabled && !fastValid)
    print_FatalError(SD_SHARED_FLASH(gbaFastIncomplete));
#endif
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && OPTION_GBA_SD_SEQ_READ
  if (OPTION_VERBOSE_PROFILE && seqAttempted) {
#if OPTION_GBA_SD_PREALLOCATE
    PcConsole.print(F("[GBA SD preallocate] status=")); PcConsole.print(uint8_t(preallocStatus));
    pcPrintSdMetricLine(SD_SHARED_FLASH(prepUs), preallocUs);
#endif
    pcPrintSdMetric(F("[GBA SD seq] blocks="), seqBlocks);
    PcConsole.print(F(" full_probes=")); PcConsole.print(seqFullProbes);
    PcConsole.print(F(" fallback=")); PcConsole.print(seqActive ? 0 : 1);
#if OPTION_GBA_SD_SEQ_PROBE_INDEXED
    PcConsole.println(F(" probe=INDEX8"));
#else
    PcConsole.println(F(" probe=ORIG"));
#endif
#if OPTION_GBA_SD_SPARSE_PANEL && defined(ENABLE_OLED)
    PcConsole.print(F("[GBA SD progress] panel_stride=")); PcConsole.println(seqActive ? 4 : 1);
#endif
#if OPTION_GBA_SD_WRITE_PREFETCH
    PcConsole.print(F("[GBA SD write prefetch] enabled=")); PcConsole.print(sdPrefetchEnabled);
    pcPrintSdMetric(F(" blocks="), sdPrefetchBlocks);
    pcPrintSdMetric(SD_SHARED_FLASH(misses), sdPrefetchMisses);
#if OPTION_GBA_SD_CRC_MODE == 1
    PcConsole.println(F(" engine=FASTCRC"));
#else
#if OPTION_GBA_SD_CRC_MODE == 2
    if (fastEnabled) PcConsole.println(F(" engine=FASTCRC"));
    else {
#endif
#if OPTION_GBA_SD_WRITE_PREFETCH_AVR_ASM
#if OPTION_GBA_SD_WRITE_PREFETCH_FAST_AVR
#if OPTION_GBA_SD_WRITE_PREFETCH_SCHEDULED_AVR
    PcConsole.print(F(" engine=AVR3 early_poll_blocks=")); PcConsole.println(gbaSdEarlyPollBlocks);
#else
    PcConsole.println(F(" engine=AVR2"));
#endif
#else
    PcConsole.println(F(" engine=AVR"));
#endif
#else
    PcConsole.println(F(" engine=C"));
#endif
#if OPTION_GBA_SD_CRC_MODE == 2
    }
#endif
#endif
#endif
  }
#endif
  if(OPTION_VERBOSE_PROFILE && usePrefetch) {
    PcConsole.print(F("[Prefetch] GBA blocks=")); PcConsole.println(prefetchedBlocks);
  }
#if OPTION_GBA_SD_CRC_MODE != 0
  if (fastEnabled) {
    fastRaw = fastCrc.raw;
#if OPTION_VERBOSE_PROFILE
    pcPrintSdMetric(F("[GBA SD FASTCRC] mode=FAST readback=0 bytes="), fastCrc.bytes);
    pcPrintSdMetric(SD_SHARED_FLASH(fusedBlocks), fastFusedBlocks);
    pcPrintSdMetricLine(F(" plain_blocks="), fastCrc.bytes / 512UL - fastFusedBlocks);
#else
    pcPrintSdMetricLine(F("[GBA SD FASTCRC] mode=FAST readback=0 bytes="), fastCrc.bytes);
#endif
    return true;
  }
  return false;
#endif
}

// Calculate the checksum of the dumped rom
#if OPTION_GBA_SD_CRC_MODE == 2
boolean compare_checksum_GBA(bool strict) {
#else
boolean compare_checksum_GBA() {
#endif
  print_Msg(FS(FSTRING_CHECKSUM));
  updateSdVerifyDisplay();

  setOutputFileName(romName, "gba");

  // last used rom folder
  EEPROM_readAnything(0, foldern);
  sprintf_P(folder, gbaRomFolderFormat, romName, foldern - 1);
#if OPTION_GBA_SD_CRC_MODE == 0
  sd.chdir(folder);
#else
#if OPTION_GBA_SD_CRC_MODE == 1
  if (!sd.chdir(folder)) {
#else
  if (!sd.chdir(folder) && strict) {
#endif
    print_Error(F("GBA FASTCRC header directory"));
    return 0;
  }
#endif

  // If file exists
  if (myFile.open(fileName, O_READ)) {
    // Read rom header
#if OPTION_GBA_SD_CRC_MODE == 2
    if (strict) {
#endif
#if OPTION_GBA_SD_CRC_MODE != 0
      // FAST requires a complete header read from the saved file.
      if (myFile.read(sdBuffer, 512) != 512) {
        closeCurrentFile();
        print_Error(F("GBA FASTCRC header read failed"));
        return 0;
      }
#endif
#if OPTION_GBA_SD_CRC_MODE == 2
    } else {
#endif
#if OPTION_GBA_SD_CRC_MODE != 1
      readSdBufferBlock();
#endif
#if OPTION_GBA_SD_CRC_MODE == 2
    }
#endif
    closeCurrentFile();

    // Calculate Checksum and turn into string
    char calcChecksumStr[3];
    formatFixedHex(calcChecksumStr, checksumHeader_GBA(sdBuffer), 2);
    print_Msg(calcChecksumStr);

    if (strcmp(calcChecksumStr, checksumStr) == 0) {
      println_Msg(FS(SharedFlashText::textOK));
      updateSdVerifyDisplay();
      return 1;
    } else {
      showInvalidChecksumTail();
      return 0;
    }
  }
  // Else show error
  else {
    print_Error(F("Failed to open rom"));
    return 0;
  }
}


/******************************************
  GBA SRAM SAVE Functions
*****************************************/
void readSRAM_GBA(boolean browseFile, uint32_t sramSize, uint32_t pos) {
  if (browseFile) {
    // Get name, add extension and convert to char array for sd lib
    createDbSaveFolder("GBA", "srm");
    showDbSaveFolder(FS(SharedFlashText::textSavingTo));
  }

  //open file on sd card
  if (!openNamedOutputFile()) {
    fatalSdError();
  }

  // Seek to a new position in the file
  if (pos != 0)
    myFile.seekCur(pos);

  for (uint32_t currAddress = 0; currAddress < sramSize; currAddress += 512) {
    for (int c = 0; c < 512; c++) {
      // Read byte
      sdBuffer[c] = readByte_GBA(currAddress + c);
    }

    // Write sdBuffer to file
    writeSdBufferBlock();
  }
  // Close the file and signal end of process
  closeAndShowDone();
}

void writeSRAM_GBA(boolean browseFile, uint32_t sramSize, uint32_t pos) {
  if (browseFile) {
    browseRootFileWithPathAndClear(FS(SharedFlashText::textSelectSrmFile));
  }

  //open file on sd card
  if (openSelectedFileForRead()) {

    // Seek to a new position in the file
    if (pos != 0)
      myFile.seekCur(pos);

    for (uint32_t currAddress = 0; currAddress < sramSize; currAddress += 512) {
      //fill sdBuffer
      readSdBufferBlock();

      for (int c = 0; c < 512; c++) {
        // Write byte
        writeByte_GBA(currAddress + c, sdBuffer[c]);
      }
    }
    // Close the file:
    closeAndShowSramWritten();

  } else {
    reportMissingFile();
  }
}

unsigned long verifySRAM_GBA(unsigned long sramSize, uint32_t pos) {
  //open file on sd card
  if (openSelectedFileForRead()) {
    // Variable for errors
    writeErrors = 0;

    // Seek to a new position in the file
    if (pos != 0)
      myFile.seekCur(pos);

    for (unsigned long currAddress = 0; currAddress < sramSize; currAddress += 512) {
      //fill sdBuffer
      readSdBufferBlock();

      for (int c = 0; c < 512; c++) {
        // Read byte
        if (readByte_GBA(currAddress + c) != sdBuffer[c]) {
          writeErrors++;
        }
      }
    }
    // Close the file:
    closeCurrentFile();

    if (writeErrors == 0) {
      showVerifiedAndUpdate();
    } else {
      showVerificationErrorCount(writeErrors);
    }

    return writeErrors;
  } else {
    print_Error(open_file_STR);
    return 1;
  }
}

/******************************************
  GBA FRAM SAVE Functions
*****************************************/
// MB85R256 FRAM (Ferroelectric Random Access Memory) 32,768 words x 8 bits
static void setupSaveReadR42_GBA() __attribute__((noinline));
static void setupSaveReadR42_GBA() {
  // Output a HIGH signal on CS_ROM(PH3) WE_SRAM(PH5)
  PORTH |= (1 << 3) | (1 << 5);

  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;

  // Set data pins to input
  DDRC = 0x00;

  // Output a LOW signal on  CE_SRAM(PH0) and OE_SRAM(PH6)
  PORTH &= ~((1 << 0) | (1 << 6));
}

void readFRAM_GBA(unsigned long framSize) {
  setupSaveReadR42_GBA();

  // Get name, add extension and convert to char array for sd lib
  createDbSaveFolder("GBA", "srm");
  display_Clear();
  showDbSaveFolder(FS(SharedFlashText::textSavingTo));
  if (!openNamedOutputFile())
    fatalSdError();

  for (unsigned long currAddress = 0; currAddress < framSize; currAddress += 512) {
    for (int c = 0; c < 512; c++) {
      // Pull OE_SRAM(PH6) HIGH
      PORTH |= (1 << 6);

      // Set address
      PORTF = (currAddress + c) & 0xFF;
      PORTK = ((currAddress + c) >> 8) & 0xFF;

      // Arduino running at 16Mhz -> one nop = 62.5ns
      // Leave CS_SRAM HIGH for at least 85ns
      __asm__("nop\n\t"
              "nop\n\t");

      // Pull OE_SRAM(PH6) LOW
      PORTH &= ~(1 << 6);

      // Hold address for at least 25ns and wait 150ns before access
      __asm__("nop\n\t"
              "nop\n\t"
              "nop\n\t");

      // Read byte
      sdBuffer[c] = PINC;
    }
    // Write sdBuffer to file
    writeSdBufferBlock();
  }
  // Close the file and signal end of process
  closeAndShowDone();
}

// Write file to SRAM
void writeFRAM_GBA(boolean browseFile, unsigned long framSize) {
  // Output a HIGH signal on CS_ROM(PH3) and OE_SRAM(PH6)
  PORTH |= (1 << 3) | (1 << 6);

  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;

  // Set data port to output
  DDRC = 0xFF;

  // Output a LOW signal on CE_SRAM(PH0) and WE_SRAM(PH5)
  PORTH &= ~((1 << 0) | (1 << 5));

  if (browseFile) {
    browseRootFileWithPathAndClear(FS(SharedFlashText::textSelectSrmFile));
  } else
    sprintf(filePath, "%s", fileName);

  //open file on sd card
  if (openSelectedFileForRead()) {
    for (unsigned long currAddress = 0; currAddress < framSize; currAddress += 512) {
      //fill sdBuffer
      readSdBufferBlock();

      for (int c = 0; c < 512; c++) {
        // Output Data on PORTC
        PORTC = sdBuffer[c];

        // Arduino running at 16Mhz -> one nop = 62.5ns
        // Data setup time 50ns
        __asm__("nop\n\t");

        // Pull WE_SRAM (PH5) HIGH
        PORTH |= (1 << 5);

        // Set address
        PORTF = (currAddress + c) & 0xFF;
        PORTK = ((currAddress + c) >> 8) & 0xFF;

        // Leave WE_SRAM (PH5) HIGH for at least 85ns
        __asm__("nop\n\t"
                "nop\n\t");

        // Pull WE_SRAM (PH5) LOW
        PORTH &= ~(1 << 5);

        // Hold address for at least 25ns and wait 150ns before next write
        __asm__("nop\n\t"
                "nop\n\t"
                "nop\n\t");
      }
    }
    // Close the file:
    closeAndShowSramWritten();

  } else {
    reportMissingFile();
  }
}

// Check if the SRAM was written without any error
unsigned long verifyFRAM_GBA(unsigned long framSize) {
  setupSaveReadR42_GBA();

  //open file on sd card
  if (openSelectedFileForRead()) {

    // Variable for errors
    writeErrors = 0;

    for (unsigned long currAddress = 0; currAddress < framSize; currAddress += 512) {
      //fill sdBuffer
      readSdBufferBlock();

      for (int c = 0; c < 512; c++) {
        // Pull OE_SRAM(PH6) HIGH
        PORTH |= (1 << 6);

        // Set address
        PORTF = (currAddress + c) & 0xFF;
        PORTK = ((currAddress + c) >> 8) & 0xFF;

        // Arduino running at 16Mhz -> one nop = 62.5ns
        // Leave CS_SRAM HIGH for at least 85ns
        __asm__("nop\n\t"
                "nop\n\t");

        // Pull OE_SRAM(PH6) LOW
        PORTH &= ~(1 << 6);

        // Hold address for at least 25ns and wait 150ns before access
        __asm__("nop\n\t"
                "nop\n\t"
                "nop\n\t");

        // Read byte
        if (PINC != sdBuffer[c]) {
          writeErrors++;
        }
      }
    }

    // Close the file:
    closeCurrentFile();
    return writeErrors;
  } else {
    print_Error(open_file_STR);
    return 1;
  }
}

/******************************************
  GBA FLASH SAVE Functions
*****************************************/
void initOutputFlash_GBA() {
  // Output a HIGH signal on CS_ROM(PH3) WE_FLASH(PH5) and OE_FLASH(PH6)
  PORTH |= (1 << 3) | (1 << 5) | (1 << 6);

  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  // Set data pins to output
  DDRC = 0xFF;

  // Output a LOW signal on CE_FLASH(PH0)
  PORTH &= ~(1 << 0);
}

// SST 39VF512 Flashrom
static void __attribute__((noinline)) sendSaveFlashCmdR62_GBA(byte command) {
  writeByteFlash_GBA(0x5555, 0xaa);
  writeByteFlash_GBA(0x2aaa, 0x55);
  writeByteFlash_GBA(0x5555, command);
}

void idFlash_GBA() {
  initOutputFlash_GBA();

  // ID command sequence
  sendSaveFlashCmdR62_GBA(0x90);

  // Set data pins to input
  DDRC = 0x00;

  // Output a LOW signal on OE_FLASH(PH6)
  PORTH &= ~(1 << 6);

  // Wait 150ns before reading ID
  // Arduino running at 16Mhz -> one nop = 62.5ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read the two id bytes into a string
  flashid = readByteFlash_GBA(0) << 8;
  flashid |= readByteFlash_GBA(1);
  formatFlashId();

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);
}

// Reset FLASH
void resetFLASH_GBA() {
  initOutputFlash_GBA();

  // Reset command sequence
  writeByteFlash_GBA(0x5555, 0xAA);
  writeByteFlash_GBA(0x2AAA, 0x55);
  writeByteFlash_GBA(0x5555, 0xf0);
  writeByteFlash_GBA(0x5555, 0xf0);

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);

  // Wait
  delay(100);
}

byte readByteFlash_GBA(uint16_t myAddress) {
  // Set address
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;

  // Wait until byte is ready to read
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read byte
  byte tempByte = PINC;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  return tempByte;
}

void writeByteFlash_GBA(uint16_t myAddress, byte myData) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTC = myData;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WE_FLASH(PH5) to LOW
  PORTH &= ~(1 << 5);

  // Leave WE low for at least 40ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WE_FLASH(PH5) to HIGH
  PORTH |= (1 << 5);

  // Leave WE high for a bit
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

// Erase FLASH
void eraseFLASH_GBA() {
  initOutputFlash_GBA();

  // Erase command sequence
  sendSaveFlashCmdR62_GBA(0x80);
  sendSaveFlashCmdR62_GBA(0x10);

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);

  // Wait until all is erased
  delay(500);
}

static void __attribute__((noinline)) setupFlashInputR102_GBA() {
  // Output a HIGH signal on CS_ROM(PH3) WE_FLASH(PH5)
  PORTH |= (1 << 3) | (1 << 5);

  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  // Set address to 0
  PORTF = 0x00;
  PORTK = 0x00;

  // Set data pins to input
  DDRC = 0x00;
}

boolean blankcheckFLASH_GBA(uint32_t flashSize) {
  setupFlashInputR102_GBA();
  // Disable Pullups
  //PORTC = 0x00;

  boolean blank = 1;

  // Output a LOW signal on  CE_FLASH(PH0)
  PORTH &= ~(1 << 0);

  // Output a LOW signal on OE_FLASH(PH6)
  PORTH &= ~(1 << 6);

  for (uint32_t currAddress = 0; currAddress < flashSize && blank; currAddress += 512) {
    // Fill buffer
    for (int c = 0; c < 512; c++) {
      // Read byte
      sdBuffer[c] = readByteFlash_GBA(currAddress + c);
    }
    // Check buffer
    for (uint32_t currByte = 0; currByte < 512 && (currByte + currAddress) < flashSize; currByte++) {
      if (sdBuffer[currByte] != 0xFF) {
        print_Error(FS(SharedFlashText::textEraseFailed));
        blank = 0;
        break;
      }
    }
  }
  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);

  return blank;
}

// The MX29L010 is 131072 bytes in size and has 16 sectors per bank
// each sector is 4096 bytes, there are 32 sectors total
// therefore the bank size is 65536 bytes, so we have two banks in total
void switchBank_GBA(byte bankNum) {
  initOutputFlash_GBA();

  // Switch bank command sequence
  writeByte_GBA(0x5555, 0xAA);
  writeByte_GBA(0x2AAA, 0x55);
  writeByte_GBA(0x5555, 0xB0);
  writeByte_GBA(0x0000, bankNum);

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);
}

void readFLASH_GBA(boolean browseFile, uint32_t flashSize, uint32_t pos, bool closeFile) {
  setupFlashInputR102_GBA();

  if (browseFile) {
    // Get name, add extension and convert to char array for sd lib
    createDbSaveFolder("GBA", "fla");
    showDbSaveFolder(FS(SharedFlashText::textSavingTo));
  }

  //open file on sd card
  if (!myFile && !openNamedOutputFile()) {
    fatalSdError();
  }

  // Seek to a new position in the file
  if (pos != 0)
    myFile.seekSet(pos);

  // Output a LOW signal on CE_FLASH(PH0)
  PORTH &= ~(1 << 0);

  // Output a LOW signal on OE_FLASH(PH6)
  PORTH &= ~(1 << 6);

  for (uint32_t currAddress = 0; currAddress < flashSize; currAddress += 512) {
    for (int c = 0; c < 512; c++) {
      // Read byte
      sdBuffer[c] = readByteFlash_GBA(currAddress + c);
    }
    // Write sdBuffer to file
    writeSdBufferBlock();
  }
  if (closeFile)
    closeCurrentFile();

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);

  // Signal end of process
  showDoneAndUpdate();
}

void busyCheck_GBA(uint16_t currByte) {
  // Set data pins to input
  DDRC = 0x00;
  // Output a LOW signal on OE_FLASH(PH6)
  PORTH &= ~(1 << 6);
  // Read PINC
  while (PINC != sdBuffer[currByte]) {}
  // Output a HIGH signal on OE_FLASH(PH6)
  PORTH |= (1 << 6);
  // Set data pins to output
  DDRC = 0xFF;
}

static void beginSaveFlashProgram_GBA() __attribute__((noinline));
static void beginSaveFlashProgram_GBA() {
  sendSaveFlashCmdR62_GBA(0xa0);
}

static void showMissingSaveP17_GBA() __attribute__((noinline));
static void showMissingSaveP17_GBA() {
  println_Msg(FS(SharedFlashText::textError));
  reportMissingFile();
}

void writeFLASH_GBA(boolean browseFile, uint32_t flashSize, uint32_t pos, boolean isAtmel) {
  // Output a HIGH signal on CS_ROM(PH3) WE_FLASH(PH5) and OE_FLASH(PH6)
  PORTH |= (1 << 3) | (1 << 5) | (1 << 6);

  // Set address ports to output
  DDRF = 0xFF;
  DDRK = 0xFF;
  // Set data port to output
  DDRC = 0xFF;

  if (browseFile) {
    browseRootFileWithPathAndClear(FS(SharedFlashText::textSelectFlaFile));
  }

  print_Msg(FS(SharedFlashText::textWritingFlash));
  display_Update();

  //open file on sd card
  if (openSelectedFileForRead()) {

    // Seek to a new position in the file
    if (pos != 0)
      myFile.seekCur(pos);

    // Output a LOW signal on CE_FLASH(PH0)
    PORTH &= ~(1 << 0);

    if (!isAtmel) {
      for (uint32_t currAddress = 0; currAddress < flashSize; currAddress += 512) {
        //fill sdBuffer
        readSdBufferBlock();

        for (int c = 0; c < 512 && (currAddress + c) < flashSize; c++) {
          // Write command sequence
          beginSaveFlashProgram_GBA();
          // Write current byte
          writeByteFlash_GBA(currAddress + c, sdBuffer[c]);

          // Wait
          busyCheck_GBA(c);
        }
      }
    } else {
      for (uint32_t currAddress = 0; currAddress < flashSize; currAddress += 128) {
        //fill sdBuffer
        readSdBuffer128();

        // Write command sequence
        beginSaveFlashProgram_GBA();
        for (int c = 0; c < 128; c++) {
          writeByteFlash_GBA(currAddress + c, sdBuffer[c]);
        }
        delay(15);
      }
    }
    // Set CS_FLASH(PH0) high
    PORTH |= (1 << 0);

    // Close the file:
    closeAndShowDone();

  } else {
    showMissingSaveP17_GBA();
  }
}

// Check if the Flashrom was written without any error
unsigned long verifyFLASH_GBA(uint32_t flashSize, uint32_t pos) {
  setupSaveReadR42_GBA();

  // Signal beginning of process
  print_Msg(F("Verify..."));
  display_Update();

  unsigned long wrError = 0;

  //open file on sd card
  if (!openSelectedFileForRead()) {
    fatalSdError();
  }

  // Seek to a new position in the file
  if (pos != 0)
    myFile.seekCur(pos);

  for (unsigned long currAddress = 0; currAddress < flashSize; currAddress += 512) {
    readSdBufferBlock();

    for (int c = 0; c < 512 && (currAddress + c) < flashSize; c++) {
      // Read byte
      if (sdBuffer[c] != readByteFlash_GBA(currAddress + c)) {
        wrError++;
      }
    }
  }
  closeCurrentFile();

  // Set CS_FLASH(PH0) high
  PORTH |= (1 << 0);

  if (wrError == 0) {
    printOkLine();
  } else {
    print_Msg(wrError);
    print_Error(F(" Errors"));
  }

  return wrError;
}

/******************************************
  GBA Eeprom SAVE Functions
*****************************************/
// Write eeprom from file
void writeEeprom_GBA(word eepSize) {
  // Launch Filebrowser
  browseRootFileWithPathAndClear(FS(SharedFlashText::textSelectEepFile));

  print_Msg(FS(SharedFlashText::textWritingEEPROM));
  display_Update();

  //open file on sd card
  if (openSelectedFileForRead()) {
    for (word i = 0; i < eepSize * 16; i += 64) {
      // Fill romBuffer
      readSdBufferBlock();
      // Disable interrupts for more uniform clock pulses
      noInterrupts();
      // Write 512 bytes
      writeBlock_EEP(i, eepSize);
      interrupts();

      // Wait
      delayMicroseconds(200);
    }

    // Close the file:
    closeAndShowDone();
  } else {
    showMissingSaveP17_GBA();
  }
}

// Read eeprom to file
void readEeprom_GBA(word eepSize) {
  // Get name, add extension and convert to char array for sd lib
  createDbSaveFolder("GBA", "eep");
  showDbSaveFolder(FS(SharedFlashText::textSavingTo));

  //open file on sd card
  if (!openNamedOutputFile()) {
    fatalSdError();
  }

  // Each block contains 8 Bytes, so for a 8KB eeprom 1024 blocks need to be read
  for (word currAddress = 0; currAddress < eepSize * 16; currAddress += 64) {
    // Disable interrupts for more uniform clock pulses
    noInterrupts();
    // Fill sd Buffer
    readBlock_EEP(currAddress, eepSize);
    interrupts();

    // Write sdBuffer to file
    writeSdBufferBlock();

    // Wait
    delayMicroseconds(200);
  }
  closeCurrentFile();
}

// Send address as bits to eeprom
void send_GBA(word currAddr, word numBits) {
  if (!numBits) return;
  for (word mask = 1U << (numBits - 1); mask; mask >>= 1) {
    if (currAddr & mask) PORTF |= (1 << 0);
    else PORTF &= ~(1 << 0);
    PORTH &= ~(1 << 5);
    PORTH |= (1 << 5);
  }
}

// Write 512K eeprom block
static void setupEepromPins_GBA() {
  // Setup
  // Set CS_ROM(PH3) WR(PH5) RD(PH6) to Output
  DDRH |= (1 << 3) | (1 << 5) | (1 << 6);
  // Set A0(PF0) to Output
  DDRF |= (1 << 0);
  // Set A23/D7(PC7) to Output
  DDRC |= (1 << 7);

  // Set CS_ROM(PH3) WR(PH5) RD(PH6) to High
  PORTH |= (1 << 3) | (1 << 5) | (1 << 6);
  // Set A0(PF0) to High
  PORTF |= (1 << 0);
  // Set A23/D7(PC7) to High
  PORTC |= (1 << 7);

  __asm__("nop\n\t"
          "nop\n\t");
}

void writeBlock_EEP(word startAddr, word eepSize) {
  setupEepromPins_GBA();

  const byte* nextByte = sdBuffer;
  // Write 64*8=512 bytes
  for (word currAddr = startAddr; currAddr < startAddr + 64; currAddr++) {
    // Set CS_ROM(PH3) to LOW
    PORTH &= ~(1 << 3);

    // Send write request "10"
    // Set A0(PF0) to High
    PORTF |= (1 << 0);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // Set WR(PH5) to High
    PORTH |= (1 << 5);
    // Set A0(PF0) to LOW
    PORTF &= ~(1 << 0);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // Set WR(PH5) to High
    PORTH |= (1 << 5);

    // Send either 6 or 14 bit address
    if (eepSize == 4) {
      send_GBA(currAddr, 6);
    } else {
      send_GBA(currAddr, 14);
    }

    __asm__("nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");

    // Send data
    for (byte currByte = 0; currByte < 8; currByte++) {
      send_GBA(*nextByte++, 8);
    }

    // Send stop bit
    // Set A0(PF0) to LOW
    PORTF &= ~(1 << 0);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // WR(PH5) to High
    PORTH |= (1 << 5);

    // Set CS_ROM(PH3) to High
    PORTH |= (1 << 3);

    // Wait until done
    // Set A0(PF0) to Input
    DDRF &= ~(1 << 0);

    do {
      // Set  CS_ROM(PH3) RD(PH6) to LOW
      PORTH &= ~((1 << 3) | (1 << 6));
      // Set  CS_ROM(PH3) RD(PH6) to High
      PORTH |= (1 << 3) | (1 << 6);
    } while ((PINF & 0x1) == 0);

    // Set A0(PF0) to Output
    DDRF |= (1 << 0);
  }
}

// Reads 512 bytes from eeprom
void readBlock_EEP(word startAddress, word eepSize) {
  setupEepromPins_GBA();

  // Read 64*8=512 bytes
  byte* output = sdBuffer;
  for (word currAddr = startAddress; currAddr < startAddress + 64; currAddr++) {
    // Set CS_ROM(PH3) to LOW
    PORTH &= ~(1 << 3);

    // Send read request "11"
    // Set A0(PF0) to High
    PORTF |= (1 << 0);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // Set WR(PH5) to High
    PORTH |= (1 << 5);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // Set WR(PH5) to High
    PORTH |= (1 << 5);

    // Send either 6 or 14 bit address
    if (eepSize == 4) {
      send_GBA(currAddr, 6);
    } else {
      send_GBA(currAddr, 14);
    }

    // Send stop bit
    // Set A0(PF0) to LOW
    PORTF &= ~(1 << 0);
    // Set WR(PH5) to LOW
    PORTH &= ~(1 << 5);
    // WR(PH5) to High
    PORTH |= (1 << 5);

    // Set CS_ROM(PH3) to High
    PORTH |= (1 << 3);

    __asm__("nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");

    // Read data
    // Set A0(PF0) to Input
    DDRF &= ~(1 << 0);
    // Set CS_ROM(PH3) to low
    PORTH &= ~(1 << 3);

    // Array that holds the bits
    bool tempBits[65];

    // Ignore the first 4 bits
    for (byte i = 0; i < 4; i++) {
      // Set RD(PH6) to LOW
      PORTH &= ~(1 << 6);
      // Set RD(PH6) to High
      PORTH |= (1 << 6);
    }

    // Read the remaining 64bits into array
    for (byte currBit = 0; currBit < 64; currBit++) {
      // Set RD(PH6) to LOW
      PORTH &= ~(1 << 6);
      // Set RD(PH6) to High
      PORTH |= (1 << 6);

      // Read bit from A0(PF0)
      tempBits[currBit] = (PINF & 0x1);
    }

    // Set CS_ROM(PH3) to High
    PORTH |= (1 << 3);
    // Set A0(PF0) to High
    PORTF |= (1 << 0);
    // Set A0(PF0) to Output
    DDRF |= (1 << 0);

    // OR 8 bits into one byte for a total of 8 bytes
    for (byte j = 0; j < 64; j += 8) {
      byte packed = 0;
      for (byte bit = 0; bit < 8; ++bit) packed = (packed << 1) | tempBits[j + bit];
      *output++ = packed;
    }
  }
}

// Check if the SRAM was written without any error
unsigned long verifyEEP_GBA(word eepSize) {
  unsigned long wrError = 0;

  //open file on sd card
  if (!openSelectedFileForRead()) {
    fatalSdError();
  }

  // Fill sd Buffer
  for (word currAddress = 0; currAddress < eepSize * 16; currAddress += 64) {
    // Disable interrupts for more uniform clock pulses
    noInterrupts();
    readBlock_EEP(currAddress, eepSize);
    interrupts();

    // Compare
    for (int currByte = 0; currByte < 512; currByte++) {
      if (sdBuffer[currByte] != myFile.read()) {
        wrError++;
      }
    }
  }
  closeCurrentFile();

  if (wrError == 0) {
    showVerifiedAndUpdate();
  } else {
    showVerificationErrorCount(wrError);
  }

  return wrError;
}

#if defined(ENABLE_FLASH)
/******************************************
  GBA REPRO Functions (32MB Intel 4000L0YBQ0 and 16MB MX29GL128E)
*****************************************/
// Reset to read mode
void resetIntel_GBA(unsigned long partitionSize) {
  for (unsigned long currPartition = 0; currPartition < cartSize; currPartition += partitionSize) {
    writeWord_GBA(currPartition, 0xFFFF);
  }
}

void resetMX29GL128E_GBA() {
  writeWord_GAB(0, 0xF0);
}

boolean sectorCheckMX29GL128E_GBA() {
  boolean sectorProtect = 0;
  writeWord_GAB(0xAAA, 0xAA);
  writeWord_GAB(0x555, 0x55);
  writeWord_GAB(0xAAA, 0x90);
  for (unsigned long currSector = 0x0; currSector < 0xFFFFFF; currSector += 0x20000) {
    if (readWord_GAB(currSector + 0x04) != 0x0)
      sectorProtect = 1;
  }
  resetMX29GL128E_GBA();
  return sectorProtect;
}

static void showUnknownFlashVoltage_GBA() __attribute__((noinline, noreturn));
static void showUnknownFlashVoltage_GBA() {
  println_Msg(FS(SharedFlashText::textError));
  printBlankLine();
  println_Msg(FS(SharedFlashText::textUnknownFlash));
  showFlashIdAndBlank();
  print_FatalError(FS(SharedFlashText::textCheckVoltage));
}

void idFlashrom_GBA() {
  // Send Intel ID command to flashrom
  writeWord_GBA(0, 0x90);
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read flashrom ID
  flashid = readWord_GBA(0x2) & 0xFF00;
  flashid |= readWord_GBA(0x4) & 0xFF;
  formatFlashId();

  // Intel Strataflash
  if (flashid == 0x8802 || (flashid == 0x8816)) {
    cartSize = 0x2000000;
  }
  // F0088H0
  else if (flashid == 0x8812) {
    cartSize = 0x10000000;
  } else {
    // Send swapped MX29GL128E/MSP55LV128 ID command to flashrom
    writeWord_GAB(0xAAA, 0xAA);
    writeWord_GAB(0x555, 0x55);
    writeWord_GAB(0xAAA, 0x90);
    __asm__("nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");

    // Read flashrom ID
    flashid = readWord_GAB(0x2);
    formatFlashId();

    // MX29GL128E or MSP55LV128
    if (flashid == 0x227E) {
      // MX is 0xC2 and MSP is 0x4 or 0x1
      romType = (readWord_GAB(0x0) & 0xFF);
      cartSize = 0x1000000;
      resetMX29GL128E_GBA();
    } else {
      showUnknownFlashVoltage_GBA();
    }
  }
}

boolean blankcheckFlashrom_GBA() {
  boolean blank = 1;

  for (unsigned long currByte = 0; currByte < fileSize; currByte += 2) {
    // Check if all bytes are 0xFFFF
    if (readWord_GBA(currByte) != 0xFFFF) {
      currByte = fileSize;
      blank = 0;
    }
  }
  if (blank) {
    return 1;
  } else {
    return 0;
  }
}

static void eraseIntelBlock_GBA(unsigned long currBlock) __attribute__((noinline));
static void eraseIntelBlock_GBA(unsigned long currBlock) {
  writeWord_GBA(currBlock, 0x60);
  writeWord_GBA(currBlock, 0xD0);
  writeWord_GBA(currBlock, 0x20);
  writeWord_GBA(currBlock, 0xD0);
  word statusReg = readWord_GBA(currBlock);
  while ((statusReg | 0xFF7F) != 0xFFFF) {
    statusReg = readWord_GBA(currBlock);
  }
}

void eraseIntel4000_GBA() {
  // If the game is smaller than 16Mbit only erase the needed blocks
  unsigned long lastBlock = 0xFFFFFF;
  if (fileSize < 0xFFFFFF)
    lastBlock = fileSize;

  // Erase 4 blocks with 16kwords each
  for (unsigned long currBlock = 0x0; currBlock < 0x1FFFF; currBlock += 0x8000) {
    eraseIntelBlock_GBA(currBlock);
  }

  // Erase 126 blocks with 64kwords each
  for (unsigned long currBlock = 0x20000; currBlock < lastBlock; currBlock += 0x1FFFF) {
    eraseIntelBlock_GBA(currBlock);
    // Blink led
    blinkLED();
  }

  // Erase the second chip
  if (fileSize > 0xFFFFFF) {
    // 126 blocks with 64kwords each
    for (unsigned long currBlock = 0x1000000; currBlock < 0x1FDFFFF; currBlock += 0x1FFFF) {
      eraseIntelBlock_GBA(currBlock);
      // Blink led
      blinkLED();
    }

    // 4 blocks with 16kword each
    for (unsigned long currBlock = 0x1FE0000; currBlock < 0x1FFFFFF; currBlock += 0x8000) {
      eraseIntelBlock_GBA(currBlock);
      // Blink led
      blinkLED();
    }
  }
}

void eraseIntel4400_GBA() {
  // If the game is smaller than 32Mbit only erase the needed blocks
  unsigned long lastBlock = 0x1FFFFFF;
  if (fileSize < 0x1FFFFFF)
    lastBlock = fileSize;

  // Erase 4 blocks with 16kwords each
  for (unsigned long currBlock = 0x0; currBlock < 0x1FFFF; currBlock += 0x8000) {
    eraseIntelBlock_GBA(currBlock);
  }

  // Erase 255 blocks with 64kwords each
  for (unsigned long currBlock = 0x20000; currBlock < lastBlock; currBlock += 0x1FFFF) {
    eraseIntelBlock_GBA(currBlock);
    // Blink led
    blinkLED();
  }

  /* No need to erase the second chip as max rom size is 32MB
    if (fileSize > 0x2000000) {
    // 255 blocks with 64kwords each
    for (unsigned long currBlock = 0x2000000; currBlock < 0x3FDFFFF; currBlock += 0x1FFFF) {
      // Unlock Block
      writeWord_GBA(currBlock, 0x60);
      writeWord_GBA(currBlock, 0xD0);

      // Erase Command
      writeWord_GBA(currBlock, 0x20);
      writeWord_GBA(currBlock, 0xD0);

      // Read the status register
      word statusReg = readWord_GBA(currBlock);
      while ((statusReg | 0xFF7F) != 0xFFFF) {
        statusReg = readWord_GBA(currBlock);
      }
      // Blink led
      blinkLED();
    }

    // 4 blocks with 16kword each
    for (unsigned long currBlock = 0x3FE0000; currBlock < 0x3FFFFFF; currBlock += 0x8000) {
      // Unlock Block
      writeWord_GBA(currBlock, 0x60);
      writeWord_GBA(currBlock, 0xD0);

      // Erase Command
      writeWord_GBA(currBlock, 0x20);
      writeWord_GBA(currBlock, 0xD0);

      // Read the status register
      word statusReg = readWord_GBA(currBlock);
      while ((statusReg | 0xFF7F) != 0xFFFF) {
        statusReg = readWord_GBA(currBlock);
      }
      // Blink led
      blinkLED();
    }
    }*/
}

static void sectorEraseAMD_GBA(unsigned long sectorStep) __attribute__((noinline));
static void sectorEraseAMD_GBA(unsigned long sectorStep) {
  for (unsigned long currSector = 0; currSector < 0xFFFFFF; currSector += sectorStep) {
    writeWord_GAB(0xAAA, 0xAA);
    writeWord_GAB(0x555, 0x55);
    writeWord_GAB(0xAAA, 0x80);
    writeWord_GAB(0xAAA, 0xAA);
    writeWord_GAB(0x555, 0x55);
    writeWord_GAB(currSector, 0x30);

    // Read the status register
    word statusReg = readWord_GAB(currSector);
    while ((statusReg | 0xFF7F) != 0xFFFF) {
      statusReg = readWord_GAB(currSector);
    }
    // Blink LED
    blinkLED();
  }
}

void sectorEraseMSP55LV128_GBA() {
  sectorEraseAMD_GBA(0x10000);
}

void sectorEraseMX29GL128E_GBA() {
  sectorEraseAMD_GBA(0x20000);
}

void writeIntel4000_GBA() {
  for (unsigned long currBlock = 0; currBlock < fileSize; currBlock += 0x20000) {
    // Blink led
    blinkLED();

    // Write to flashrom
    for (unsigned long currSdBuffer = 0; currSdBuffer < 0x20000; currSdBuffer += 512) {
      // Fill SD buffer
      readSdBufferBlock();

      // Write 32 words at a time
      for (int currWriteBuffer = 0; currWriteBuffer < 512; currWriteBuffer += 64) {
        // Unlock Block
        writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer, 0x60);
        writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer, 0xD0);

        // Buffered program command
        writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer, 0xE8);

        // Check Status register
        word statusReg = readWord_GBA(currBlock + currSdBuffer + currWriteBuffer);
        while ((statusReg | 0xFF7F) != 0xFFFF) {
          statusReg = readWord_GBA(currBlock + currSdBuffer + currWriteBuffer);
        }

        // Write word count (minus 1)
        writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer, 0x1F);

        // Write buffer
        for (byte currByte = 0; currByte < 64; currByte += 2) {
          // Join two bytes into one word
          word currWord = ((sdBuffer[currWriteBuffer + currByte + 1] & 0xFF) << 8) | (sdBuffer[currWriteBuffer + currByte] & 0xFF);
          writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer + currByte, currWord);
        }

        // Write Buffer to Flash
        writeWord_GBA(currBlock + currSdBuffer + currWriteBuffer + 62, 0xD0);

        // Read the status register at last written address
        statusReg = readWord_GBA(currBlock + currSdBuffer + currWriteBuffer + 62);
        while ((statusReg | 0xFF7F) != 0xFFFF) {
          statusReg = readWord_GBA(currBlock + currSdBuffer + currWriteBuffer + 62);
        }
      }
    }
  }
}

void writeMSP55LV128_GBA() {
  for (unsigned long currSector = 0; currSector < fileSize; currSector += 0x10000) {
    // Blink led
    blinkLED();

    // Write to flashrom
    for (unsigned long currSdBuffer = 0; currSdBuffer < 0x10000; currSdBuffer += 512) {
      // Fill SD buffer
      readSdBufferBlock();

      // Write 16 words at a time
      for (int currWriteBuffer = 0; currWriteBuffer < 512; currWriteBuffer += 32) {
        // Write Buffer command
        writeWord_GAB(0xAAA, 0xAA);
        writeWord_GAB(0x555, 0x55);
        writeWord_GAB(currSector, 0x25);

        // Write word count (minus 1)
        writeWord_GAB(currSector, 0xF);

        // Write buffer
        word currWord;
        for (byte currByte = 0; currByte < 32; currByte += 2) {
          // Join two bytes into one word
          currWord = ((sdBuffer[currWriteBuffer + currByte + 1] & 0xFF) << 8) | (sdBuffer[currWriteBuffer + currByte] & 0xFF);
          writeWord_GBA(currSector + currSdBuffer + currWriteBuffer + currByte, currWord);
        }

        // Confirm write buffer
        writeWord_GAB(currSector, 0x29);

        // Read the status register
        word statusReg = readWord_GAB(currSector + currSdBuffer + currWriteBuffer + 30);

        while ((statusReg | 0xFF7F) != (currWord | 0xFF7F)) {
          statusReg = readWord_GAB(currSector + currSdBuffer + currWriteBuffer + 30);
        }
      }
    }
  }
}

void writeMX29GL128E_GBA() {
  for (unsigned long currSector = 0; currSector < fileSize; currSector += 0x20000) {
    // Blink led
    blinkLED();

    // Write to flashrom
    for (unsigned long currSdBuffer = 0; currSdBuffer < 0x20000; currSdBuffer += 512) {
      // Fill SD buffer
      readSdBufferBlock();

      // Write 32 words at a time
      for (int currWriteBuffer = 0; currWriteBuffer < 512; currWriteBuffer += 64) {
        // Write Buffer command
        writeWord_GAB(0xAAA, 0xAA);
        writeWord_GAB(0x555, 0x55);
        writeWord_GAB(currSector, 0x25);

        // Write word count (minus 1)
        writeWord_GAB(currSector, 0x1F);

        // Write buffer
        word currWord;
        for (byte currByte = 0; currByte < 64; currByte += 2) {
          // Join two bytes into one word
          currWord = ((sdBuffer[currWriteBuffer + currByte + 1] & 0xFF) << 8) | (sdBuffer[currWriteBuffer + currByte] & 0xFF);
          writeWord_GBA(currSector + currSdBuffer + currWriteBuffer + currByte, currWord);
        }

        // Confirm write buffer
        writeWord_GAB(currSector, 0x29);

        // Read the status register
        word statusReg = readWord_GAB(currSector + currSdBuffer + currWriteBuffer + 62);

        while ((statusReg | 0xFF7F) != (currWord | 0xFF7F)) {
          statusReg = readWord_GAB(currSector + currSdBuffer + currWriteBuffer + 62);
        }
      }
    }
  }
}

boolean verifyFlashrom_GBA() {
  // Open file on sd card
  if (openSelectedFileForRead()) {
    writeErrors = 0;

    for (unsigned long currSector = 0; currSector < fileSize; currSector += 131072) {
      // Blink led
      blinkLED();
      for (unsigned long currSdBuffer = 0; currSdBuffer < 131072; currSdBuffer += 512) {
        // Fill SD buffer
        readSdBufferBlock();

        for (int currByte = 0; currByte < 512; currByte += 2) {
          // Join two bytes into one word
          word currWord = ((sdBuffer[currByte + 1] & 0xFF) << 8) | (sdBuffer[currByte] & 0xFF);

          // Compare both
          if (readWord_GBA(currSector + currSdBuffer + currByte) != currWord) {
            writeErrors++;
            closeCurrentFile();
            return 0;
          }
        }
      }
    }
    // Close the file:
    closeCurrentFile();
    if (writeErrors == 0) {
      return 1;
    } else {
      return 0;
    }
  } else {
    fatalOpenFileError();
    return 9999;
  }
}

//******************************************
// 369in1 Repro functions
//******************************************
void reset369in1() {
  writeWord_GBA(0, 0xFF);
}

void mapBlock369in1(u32 offset) {
  // Taken from gbabf
  u32 chipAddr = (offset / 32 * 0x10000000) + (0x4000C0 + (offset & 31) * 0x20202);
  union {
    u32 addr;
    u8 byte[4];
  } addr;
  addr.addr = chipAddr;

  writeByte_GBA(0x2, addr.byte[3]);
  writeByte_GBA(0x3, addr.byte[2]);
  writeByte_GBA(0x4, addr.byte[1]);
  delay(500);
  setROM_GBA();
}

void printblockNumber(int index) {
  display_Clear();
  print_Msg(FS(SharedFlashText::textBlockNumber));
  println_Msg(index);
}

void printFileSize(int index) {
  display_Clear();
  print_Msg(FS(SharedFlashText::textFilesize));
  print_Msg(index);
  println_Msg(FS(SharedFlashText::unitMB));
}

byte selectBlockNumber(boolean option) {
  byte blockNumber;
  if (option)
    blockNumber = navigateMenu(0, 63, &printblockNumber);
  else
    blockNumber = navigateMenu(0, 32, &printFileSize);
#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
  display.setCursor(0, 56);  // Display selection at bottom
#endif
  if (option) {
    print_Msg(FS(SharedFlashText::textBlockNumber));
    println_Msg(blockNumber);
  } else {
    print_Msg(FS(SharedFlashText::textFilesize));
    print_Msg(blockNumber);
    println_Msg(FS(SharedFlashText::unitMB));
  }
  display_Update();
  delay(200);
  return blockNumber;
}

// Read 369-in-1 repro
void read369in1(byte blockNumber, byte fileSizeByte) {
  byte readBuffer[1024];
  strcpy(romName, "369in1");

  if (blockNumber != 0) {
    char ext[4];
    sprintf(ext, "B%d", blockNumber);
    createFolderAndOpenFile("GBA", "ROM", romName, ext);
  } else
    createFolderAndOpenFile("GBA", "ROM", romName, "gba");

  if (fileSizeByte == 0)
    fileSize = 0x10000000;
  else
    fileSize = (unsigned long)fileSizeByte * 1024 * 1024;

  // 64 blocks at 4MB each
  unsigned long startBank = (uint32_t(blockNumber >> 3) << 25);
  unsigned long startBlock = (uint32_t(blockNumber & 7U) << 22);
  unsigned long lastBlock = 0x2000000;
  if (fileSize < lastBlock)
    lastBlock = startBlock + fileSize;
  unsigned long lastBuffer = 0x400000;
  if (fileSize < lastBuffer)
    lastBuffer = fileSize;

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = fileSize;
  startProgressBar(totalProgressBar);

  // 256MB repro size
  for (unsigned long currBank = startBank; currBank < startBank + fileSize; currBank += 0x2000000) {
    // 32MB bank
    for (unsigned long currBlock = startBlock; currBlock < lastBlock; currBlock += 0x400000) {
      // Set-up 369-in-1 mapper
      mapBlock369in1((currBank + currBlock) >> 20);
      // 4MB Block
      for (unsigned long currBuffer = 0; currBuffer < lastBuffer; currBuffer += 1024) {
        // 1024 byte readBuffer
        for (int currWord = 0; currWord < 1024; currWord += 2) {
          word tempWord = readWord_GBA(currBlock + currBuffer + currWord);
          readBuffer[currWord] = tempWord & 0xFF;
          readBuffer[currWord + 1] = (tempWord >> 8) & 0xFF;
        }
        // Write to SD
        myFile.write(readBuffer, 1024);
        processedProgressBar += 1024;
        draw_progressbar(processedProgressBar, totalProgressBar);
      }
    }
  }
  // Close the file:
  closeCurrentFile();
}

// Erase 369-in-1 repro
void erase369in1(byte blockNumber) {
  // 64 blocks at 4MB each
  unsigned long startBank = (uint32_t(blockNumber >> 3) << 25);
  unsigned long startBlock = (uint32_t(blockNumber & 7U) << 22);
  unsigned long lastBlock = 0x2000000;
  if (fileSize < lastBlock)
    lastBlock = startBlock + fileSize;
  unsigned long lastSector = 0x400000;
  if (fileSize < lastSector)
    lastSector = fileSize;

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = (uint32_t)fileSize;
  startProgressBar(totalProgressBar);

  // 256MB repro size
  for (unsigned long currBank = startBank; currBank < startBank + fileSize; currBank += 0x2000000) {
    // 32MB bank
    for (unsigned long currBlock = startBlock; currBlock < lastBlock; currBlock += 0x400000) {
      // Set-up 369-in-1 mapper
      mapBlock369in1((currBank + currBlock) >> 20);
      // 256KB flashrom sector size
      for (unsigned long currSector = 0; currSector < lastSector; currSector += 0x40000) {
        // Unlock Sector
        writeWord_GBA(currBlock + currSector, 0x60);
        writeWord_GBA(currBlock + currSector, 0xD0);

        // Erase Command
        writeWord_GBA(currBlock + currSector, 0x20);
        writeWord_GBA(currBlock + currSector, 0xD0);

        // Read the status register
        word statusReg = readWord_GBA(currBlock + currSector);
        while ((statusReg | 0xFF7F) != 0xFFFF) {
          statusReg = readWord_GBA(currBlock + currSector);
        }
        // Blink led
        blinkLED();
        // update progress bar
        processedProgressBar += 0x40000;
        draw_progressbar(processedProgressBar, totalProgressBar);
      }
    }
  }
}

void write369in1(byte blockNumber) {
  byte writeBuffer[1024];

  // 64 blocks at 4MB each
  unsigned long startBank = (uint32_t(blockNumber >> 3) << 25);
  unsigned long startBlock = (uint32_t(blockNumber & 7U) << 22);
  unsigned long lastBlock = 0x2000000;
  if (fileSize < lastBlock)
    lastBlock = startBlock + fileSize;
  unsigned long lastSector = 0x400000;
  if (fileSize < lastSector)
    lastSector = fileSize;

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = fileSize;
  startProgressBar(totalProgressBar);

  // 32MB max GBA bank size
  for (unsigned long currBank = startBank; currBank < startBank + fileSize; currBank += 0x2000000) {

    // 4MB minimum repro block size
    for (unsigned long currBlock = startBlock; currBlock < lastBlock; currBlock += 0x400000) {
      // Set-up 369-in-1 mapper
      mapBlock369in1((currBank + currBlock) >> 20);

      // 256KB flashrom sector size
      for (unsigned long currSector = 0; currSector < lastSector; currSector += 0x40000) {
        // Unlock Sector
        //writeWord_GBA(currBlock + currSector, 0x60);
        //writeWord_GBA(currBlock + currSector, 0xD0);

        // Blink led
        blinkLED();

        // 1024B writeBuffer
        for (unsigned long currWriteBuffer = 0; currWriteBuffer < 0x40000; currWriteBuffer += 1024) {
          // Fill writeBuffer from SD card
          myFile.read(writeBuffer, 1024);

          // Buffered program command
          writeWord_GBA(currBlock + currSector + currWriteBuffer, 0xEA);

          // Check Status register
          word statusReg = readWord_GBA(currBlock + currSector + currWriteBuffer);
          while ((statusReg | 0xFF7F) != 0xFFFF) {
            statusReg = readWord_GBA(currBlock + currSector + currWriteBuffer);
          }

          // Write word count (minus 1)
          writeWord_GBA(currBlock + currSector + currWriteBuffer, 0x1FF);

          // Send writeBuffer to flashrom
          for (word currByte = 0; currByte < 1024; currByte += 2) {
            // Join two bytes into one word
            word currWord = ((writeBuffer[currByte + 1] & 0xFF) << 8) | (writeBuffer[currByte] & 0xFF);
            writeWord_GBA(currBlock + currSector + currWriteBuffer + currByte, currWord);
          }

          // Write buffer to flash
          writeWord_GBA(currBlock + currSector + currWriteBuffer + 1022, 0xD0);

          // Read the status register at last written address
          statusReg = readWord_GBA(currBlock + currSector + currWriteBuffer + 1022);
          while ((statusReg | 0xFF7F) != 0xFFFF) {
            statusReg = readWord_GBA(currBlock + currSector + currWriteBuffer + 1022);
          }
        }
        processedProgressBar += 0x40000;
        draw_progressbar(processedProgressBar, totalProgressBar);
      }
    }
  }
}

//******************************************
// Flash Repro function
//******************************************
void flashRepro_GBA(boolean option) {
  // Check flashrom ID's
  idFlashrom_GBA();

  if ((flashid == 0x8802) || (flashid == 0x8816) || (flashid == 0x227E) || (flashid == 0x8812)) {
    byte blockNum = 0;
    print_Msg(FS(SharedFlashText::textID));
    print_Msg(flashid_str);
    print_Msg(FS(SharedFlashText::textSize));
    print_Msg(cartSize / 0x100000);
    println_Msg(FS(SharedFlashText::unitMB));
    // MX29GL128E or MSP55LV128(N)
    if (flashid == 0x227E) {
      // MX is 0xC2 and MSP55LV128 is 0x4 and MSP55LV128N 0x1
      if (romType == 0xC2) {
        println_Msg(F("Macronix MX29GL128E"));
      } else if ((romType == 0x1) || (romType == 0x4)) {
        println_Msg(F("Fujitsu MSP55LV128N"));
      } else if ((romType == 0x89)) {
        println_Msg(F("Intel PC28F256M29"));
      } else if ((romType == 0x20)) {
        println_Msg(F("ST M29W128GH"));
      } else {
        print_Msg(F("romType: 0x"));
        println_Msg(romType, HEX);
        print_FatalError(F("Unknown manufacturer"));
      }
    }
    // Intel 4000L0YBQ0
    else if (flashid == 0x8802) {
      println_Msg(F("Intel 4000L0YBQ0"));
    }
    // Intel 4400L0ZDQ0
    else if (flashid == 0x8816) {
      println_Msg(FS(SharedFlashText::textIntel4400L0ZDQ0));
    }
    // F0088H0
    else if (flashid == 0x8812) {
      println_Msg(F("F0088H0"));
    }
    println_Msg("");
    showEraseReproWarning();
    printBlankLine();
    println_Msg("");
    // Prints string out of the common strings array either with or without newline
    promptAndWaitForButton();

    // Launch file browser
    resetFileBrowserToRoot();
    fileBrowser(F("Select gba file"));
    clearAndUpdateDisplay();

    // Create filepath
    appendSelectedFilePath();

    // Open file on sd card
    if (openSelectedFileForRead()) {
      // Get rom size from file
      fileSize = myFile.fileSize();
      print_Msg(FS(SharedFlashText::textFileSize));
      print_Msg(fileSize / 0x100000);
      println_Msg(FS(SharedFlashText::unitMB));
      display_Update();

      // Erase needed sectors
      if (flashid == 0x8802) {
        showErasingAndUpdate();
        eraseIntel4000_GBA();
        resetIntel_GBA(0x200000);
      } else if (flashid == 0x8816) {
        showErasingAndUpdate();
        eraseIntel4400_GBA();
        resetIntel_GBA(0x200000);
      } else if (flashid == 0x8812) {
        if (option) {
          blockNum = selectBlockNumber(1);
          display_Clear();
          showErasingAndUpdate();
          erase369in1(blockNum);
        } else {
          showErasingAndUpdate();
          erase369in1(0);
        }
        // Reset or blankcheck will fail
        reset369in1();
      } else if (flashid == 0x227E) {
        //if (sectorCheckMX29GL128E_GBA()) {
        //print_FatalError(F("Sector Protected"));
        //}
        //else {
        showErasingAndUpdate();
        if ((romType == 0xC2) || (romType == 0x89) || (romType == 0x20)) {
          //MX29GL128E
          //PC28F256M29 (0x89)
          sectorEraseMX29GL128E_GBA();
        } else if ((romType == 0x1) || (romType == 0x4)) {
          //MSP55LV128(N)
          sectorEraseMSP55LV128_GBA();
        }
        //}
      }

      //print_Msg(FS(SharedFlashText::blankCheckProgress));
      //display_Update();
      //if (blankcheckFlashrom_GBA()) {
      //println_Msg(FS(FSTRING_OK));
      //Write flashrom
      showWritingFilePath();

      if ((flashid == 0x8802) || (flashid == 0x8816)) {
        writeIntel4000_GBA();
      } else if (flashid == 0x8812) {
        if (option) {
          write369in1(blockNum);
          reset369in1();
        } else {
          write369in1(0);
          reset369in1();
        }
      } else if (flashid == 0x227E) {
        if ((romType == 0xC2) || (romType == 0x89) || (romType == 0x20)) {
          //MX29GL128E (0xC2)
          //PC28F256M29 (0x89)
          writeMX29GL128E_GBA();
        } else if ((romType == 0x1) || (romType == 0x4)) {
          //MSP55LV128(N)
          writeMSP55LV128_GBA();
        }
      }

      // Close the file:
      closeCurrentFile();
      if (flashid != 0x8812) {
        // Verify
        showVerifyingAndUpdate();
        if (flashid == 0x8802) {
          // Don't know the correct size so just take some guesses
          resetIntel_GBA(0x8000);
          delay(1000);
          resetIntel_GBA(0x100000);
          delay(1000);
          resetIntel_GBA(0x200000);
          delay(1000);
        } else if (flashid == 0x8816) {
          resetIntel_GBA(0x200000);
          delay(1000);
        } else if (flashid == 0x8812) {
          reset369in1();
          delay(1000);
        } else if (flashid == 0x227E) {
          resetMX29GL128E_GBA();
          delay(1000);
        }
        if (verifyFlashrom_GBA() == 1) {
          showOkAndUpdate();
        } else {
          print_FatalError(FS(SharedFlashText::textERROR));
        }
      }
      //} else {
      //  print_FatalError(FS(SharedFlashText::textFailed));
      //}
    } else {
      fatalOpenFileError();
    }
  } else {
    showUnknownFlashVoltage_GBA();
  }
}
#endif
#endif
//******************************************
// End of File
//******************************************
