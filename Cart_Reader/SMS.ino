//***********************************************************
// SEGA MASTER SYSTEM / MARK III / GAME GEAR / SG-1000 MODULE
//***********************************************************
#ifdef ENABLE_SMS

//******************************************
//   Menus
//******************************************
// Adapters menu
static const char SMSAdapterItem1[] PROGMEM = "SMS/MarkIII raphnet";
static const char SMSAdapterItem2[] PROGMEM = "SMS Retrode";
static const char SMSAdapterItem3[] PROGMEM = "SMS Retron3in1";
static const char SMSAdapterItem4[] PROGMEM = "GameGear Retrode";
static const char SMSAdapterItem5[] PROGMEM = "GameGear Retron3in1";
static const char SMSAdapterItem6[] PROGMEM = "SG-1000 raphnet";
static const char* const SMSAdapterMenu[] PROGMEM = { SMSAdapterItem1, SMSAdapterItem2, SMSAdapterItem3, SMSAdapterItem4, SMSAdapterItem5, SMSAdapterItem6 };

// Operations menu

// SG Operations menu

// Rom sizes menu
static const char SMSRomSizeItem1[] PROGMEM = "8 KB";
static const char SMSRomSizeItem2[] PROGMEM = "16 KB";
static const char SMSRomSizeItem3[] PROGMEM = "24 KB";
static const char SMSRomSizeItem5[] PROGMEM = "40 KB";  //SG-1000 40k mapping not yet supported
static const char SMSRomSizeItem6[] PROGMEM = "48 KB";  //SG-1000 48k mapping not yet supported
static const char SMSRomSizeItem11[] PROGMEM = "1024 KB";
static const char* const SG1RomSizeMenu[] PROGMEM = { SMSRomSizeItem1, SMSRomSizeItem2, SMSRomSizeItem3, SharedFlashText::text32KB };                                      // Rom sizes for SG-1000
static const char* const SMSRomSizeMenu[] PROGMEM = { SharedFlashText::text32KB, SharedFlashText::text64KB, SharedFlashText::text128KB, SharedFlashText::text256KB, SharedFlashText::text512KB, SMSRomSizeItem11 };  // Rom sizes for SMS and GG

// Init systems
static bool system_sms = false;     // SMS or MarkIII
static bool system_gg = false;      // GameGear
static bool system_sg1000 = false;  // SG-1000

// Init adapters
static bool adapter_raphnet = false;  // "raphnet" adapater (SMS or MIII slot)
static bool adapter_retrode = false;  // "Retrode" adapter (SMS or GG slot)
static bool adapter_retron = false;   // "Retron 3-in-1" adapter (SMS or GG slot) and "Retrofreak gear converter" adapter (MIII or GG slot)

// Manual ROM Size Selection Flag
bool manRomSizeSelected = false;

//*********************************************************
//  Main menu with systems/adapters setups to choose from
//*********************************************************
void smsMenu() {
  unsigned char SMSSetup;
  SMSSetup = chooseFlashMenuOption(F("Select your setup"), SMSAdapterMenu, 6);

  if (SMSSetup < 6) {
    if (SMSSetup < 3) system_sms = true;
    else if (SMSSetup < 5) system_gg = true;
    else system_sg1000 = true;
    if (SMSSetup == 0 || SMSSetup == 5) adapter_raphnet = true;
    else if (SMSSetup == 1 || SMSSetup == 3) adapter_retrode = true;
    else adapter_retron = true;
  }
  for (;;) operationsMenu();
}

//****************************************************
//  Create custom menu depending on selected setup
//****************************************************
void operationsMenu() {
  unsigned char SMSOperation = '3';

  if (system_sg1000) {
    SMSOperation = chooseFlashMenuOption(FS(SMSAdapterItem6), readRomResetMenu, 2);
    if (SMSOperation != 0) SMSOperation = 4;
  } else {
    convertPgm(saveSizeOperationsMenu, 5);
    const __FlashStringHelper* label = NULL;
    if (system_sms) {
      if (adapter_raphnet) label = FS(SMSAdapterItem1);
      else if (adapter_retrode) label = FS(SMSAdapterItem2);
      else if (adapter_retron) label = FS(SMSAdapterItem3);
    } else if (system_gg) {
      if (adapter_retrode) label = FS(SMSAdapterItem4);
      else if (adapter_retron) label = FS(SMSAdapterItem5);
    }
    if (label) SMSOperation = chooseMenuOption(label, 5);

  }

  switch (SMSOperation) {
    case 0:
    case 1:
    case 2:
      mode = CORE_SMS;
      setup_SMS();
      if (SMSOperation == 0)
        readROM_SMS();
      else if (SMSOperation == 1)
        readSRAM_SMS();
      else
        writeSRAM_SMS();
      break;
    case 3: // Select ROM Size
      manual_selectRomSize();
      break;
    default:
    case 4:
      // Reset
      resetArduino();
      break;
  }

  updateDisplayAndWait();
}

//********************************
//   Setup I/O
//********************************
void setup_SMS() {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

  // Set Address Pins to Output
  //A0-A7
  DDRF = 0xFF;
  //A8-A14
  DDRK = 0xFF;
  //A15
  DDRH |= (1 << 3);

  //For Retrode adapter
  if (adapter_retrode) {
    PORTH &= ~((1 << 0) | (1 << 3) | (1 << 5));
    PORTL &= ~(1 << 1);
    DDRH &= ~((1 << 0) | (1 << 5));
    DDRL &= ~((1 << 1));
    // Set Control Pins to Output OE(PH6)
    DDRH |= (1 << 6);
    // WR(PL5) and RD(PL6)
    DDRL |= (1 << 5) | (1 << 6);
    // Setting OE(PH6) HIGH
    PORTH |= (1 << 6);
    // Setting WR(PL5) and RD(PL6) HIGH
    PORTL |= (1 << 5) | (1 << 6);
  }

  // For Raphnet and Retron adapters
  else {
    // Set Control Pins to Output RST(PH0) WR(PH5) OE(PH6)
    DDRH |= (1 << 0) | (1 << 5) | (1 << 6);
    // CE(PL1)
    DDRL |= (1 << 1);
    // Setting RST(PH0) WR(PH5) OE(PH6) HIGH
    PORTH |= (1 << 0) | (1 << 5) | (1 << 6);
    // CE(PL1)
    PORTL |= (1 << 1);
  }

  if (!system_sg1000) {
    // SMS/GG ROM has 16KB banks which can be mapped to one of three slots via register writes
    // Register Slot Address space
    // $fffd    0    $0000-$3fff
    // $fffe    1    $4000-$7fff
    // $ffff    2    $8000-$bfff

    // Disable sram
    writeByte_SMS(0xFFFC, 0);

    // Map first 3 banks so we can read-out the header info
    writeByte_SMS(0xFFFD, 0);
    writeByte_SMS(0xFFFE, 1);
    writeByte_SMS(0xFFFF, 2);
  }

  fixedDelayMs<400>();

  // Read and print cart info only if ROM size not manually selected
  if (manRomSizeSelected == false) {
    getCartInfo_SMS();
  }
}

//*****************************************
//  Low level functions
//*****************************************
void writeByte_SMS(word myAddress, byte myData) {
  if (adapter_retrode && system_gg) {
    // Set Data Pins (D8-D15) to Output
    DDRA = 0xFF;
  } else {
    // Set Data Pins (D0-D7) to Output
    DDRC = 0xFF;
  }

  // Set address
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  if (!adapter_retrode) {
    // A15/M0-7(PH3) and OE(PH6) are connected
    PORTH = (PORTH & 0b11110111) | ((myAddress >> 12) & 0b00001000);
  }

  // Output data
  if (adapter_retrode && system_gg) {
    PORTA = myData;
  } else {
    PORTC = myData;
  }

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  if (adapter_retrode) {
    // Switch WR(PL5) and OE/CE(PH6) to LOW
    PORTL &= ~(1 << 5);
    PORTH &= ~(1 << 6);
  } else {
    // Switch CE(PL1) and WR(PH5) to LOW
    PORTL &= ~(1 << 1);
    PORTH &= ~(1 << 5);
  }

  // Leave WR low for at least 60ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  if (adapter_retrode) {
    // Switch WR(PL5) and OE/CE(PH6) to HIGH
    PORTH |= (1 << 6);
    PORTL |= (1 << 5);
  } else {
    // Switch CE(PL1) and WR(PH5) to HIGH
    PORTH |= (1 << 5);
    PORTL |= (1 << 1);
  }

  // Leave WR high for at least 50ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  if (adapter_retrode && system_gg) {
    // Set Data Pins (D8-D15) to Input
    DDRA = 0x00;
  } else {
    // Set Data Pins (D0-D7) to Input
    DDRC = 0x00;
  }
}

byte readByte_SMS(word myAddress) {
  if (adapter_retrode && system_gg) {
    // Set Data Pins (D8-D15) to Input
    DDRA = 0x00;
  } else {
    // Set Data Pins (D0-D7) to Input
    DDRC = 0x00;
  }

  // Set Address
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  if (!adapter_retrode) {
    // A15/M0-7(PH3) and OE(PH6) are connected
    PORTH = (PORTH & 0b11110111) | ((myAddress >> 12) & 0b00001000);
  }

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  if (adapter_retrode) {
    // Switch RD(PL6) and OE(PH6) to LOW
    PORTL &= ~(1 << 6);
    PORTH &= ~(1 << 6);
  } else {
    // Switch CE(PL1) and OE(PH6) to LOW
    PORTL &= ~(1 << 1);
    PORTH &= ~(1 << 6);
  }

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read
  byte tempByte = (adapter_retrode && system_gg) ? PINA : PINC;

  if (adapter_retrode) {
    // Switch RD(PL6) and OE(PH6) to HIGH
    PORTH |= (1 << 6);
    PORTL |= (1 << 6);
  } else {
    // Switch CE(PL1) and OE(PH6) to HIGH
    PORTH |= (1 << 6);
    PORTL |= (1 << 1);
  }

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  return tempByte;
}

byte readNibble(byte data, byte number) {
  return ((data >> (number * 4)) & 0xF);
}

//*****************************************
//  Cartridges functions
//*****************************************
static void showSizeP21_SMS() __attribute__((noinline));
static void showSizeP21_SMS() {
  printKibibytes(READ_STATE32(cartSize));
  println_Msg(FS(SharedFlashText::unitKB));
}

static void __attribute__((noinline)) readHeaderR103_SMS(char* dest, word start, byte len) {
  for (byte i = 0; i < len; ++i)
    dest[i] = char(readByte_SMS(start + i));
  dest[len] = '\0';
}

void getCartInfo_SMS() {
  static const char segaSignature[] PROGMEM = "TMR SEGA";
  byte cartNib = readNibble(readByte_SMS(0x7FFF), 0);

  // Get rom size from header
  //    Note: Common for this value to be smaller than the actual value.
  //          Normally used for BIOS checksum calculations on export hardware (non JP).
  // Header size in 8 KiB units; zero denotes an unsupported code.
  static const uint8_t romSizeUnits[] PROGMEM = { 32, 64, 64, 16, 0, 0, 0, 0, 0, 0, 1, 2, 4, 6, 8, 16 };
  const byte units = cartNib < sizeof(romSizeUnits) ? pgm_read_byte(&romSizeUnits[cartNib]) : 0;
  WRITE_STATE32(cartSize, (uint32_t)(units ? units : 6) * 8192UL);
  if (!units) rgbLed(blue_color);

  // Get rom name (expecting "TMR SEGA" string)
  readHeaderR103_SMS(romName, 0x7FF0, 8);

  // Attempt to detect cart size by checking if "TMR SEGA" is mirrored
  // Based on https://www.raphnet.net/electronique/sms_cartridge_programmer/index_en.php#6
  // Note: Logic does not work on US CloudMaster (256K) and Penquin Land (128K) SMS carts.
  //       Both detect as 512 KB based on the logic below.
  if (strcmp_P(romName, segaSignature) == 0) {
    byte bank = 1;
    char romNameBuf[9];
    while (bank < 64) { // Total number of possible banks: 1 MiB / 16 (KiB/Bank)
      bank++; // Increment the bank
      writeByte_SMS(0xfffe, bank); // Load bank into slot 1
      readHeaderR103_SMS(romNameBuf, 0x7FF0, 8);

      // Debug info:
      // print_Msg(FS(SharedFlashText::textBank));
      // println_Msg(bank);
      // print_Msg(F("Parsed ROM name: "));
      // println_Msg(romNameBuf);
      // printBlankLine();

      if (strcmp(romNameBuf, romName) == 0) {
        break;
      }
    }
    if (bank > 2) { // 32 KiB is the smallest SMS/GG ROM size
      WRITE_STATE32(cartSize, (bank - 1) * 16384UL);
    }

    // Debug info:
    // print_Msg(F("Calculated ROM Size: "));
    // println_Msg(cartSize);

    // Reset Bank Slot 1
    writeByte_SMS(0xFFFE, 1);

    // Display header info
    display_Clear();
    if (system_sms) {
      println_Msg(UI_TEXT("SMS Header:"));
    } else {
      println_Msg(UI_TEXT("GG Header:"));
    }
  } else { // romName != "TMR SEGA"
    // Fix for "Fantasy Zone (J) (V1.0)" that has not the normal header, but "COPYRIGHT SEGAPRG. BY T.ASAI".
    char headerFZ[29];
    if (strcmp_P(romName, PSTR("G. BY T.A")) != 0) {
      readHeaderR103_SMS(headerFZ, 0x7FE0, 28);

      if (strcmp_P(headerFZ, PSTR("COPYRIGHT SEGAPRG. BY T.ASAI")) == 0) {
        strcpy_P(romName, segaSignature);
        WRITE_STATE32(cartSize, 131072); // 128 KiB
      }
    }

    manual_selectRomSize();

    // Display cart info
    clearAndPrintFlashLine(UI_TEXT("SMS/GG header not found"));
  }

  printSpaceLine();
  showRomNameLine();
  showSizeP21_SMS();
  printSpaceLine();

  // Wait for user input
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
#endif

  // Turn off LED
  rgbLed(black_color);
}

void manual_selectRomSize() {
  // Set rom size manually
  const bool sg = system_sg1000;
  const byte count = sg ? 4 : 6;
  const byte choice = chooseFlashMenuOption(FS(SharedFlashText::textSelectRomSizeShort),
                                           sg ? SG1RomSizeMenu : SMSRomSizeMenu, count);
  if (choice < count) {
    const byte units8K = sg ? choice + 1 : byte(4U << choice);
    WRITE_STATE32(cartSize, uint32_t(units8K) << 13);
  }

  setUnknownPrefixR49(romName);
  romName[7] = 0; // Use default UNKNOWN rom name upon manual selection
  manRomSizeSelected = true; // This ensures manually selected value is used upon read from the menu

  // Display info
  clearAndPrintFlash(F("Selected Size: "));
  showSizeP21_SMS();

  printPressButtonPrompt();
}

//******************************************
//  Read ROM and save it to the SD card
//******************************************
static void readBlock_SMS(word start, uint8_t* buffer) __attribute__((noinline));
static void readBlock_SMS(word start, uint8_t* buffer) {
  for (int currByte = 0; currByte < 512; currByte++) {
    buffer[currByte] = readByte_SMS(start + currByte);
  }
}
static void readSaveBlockR38_SMS(word start) {
  readBlock_SMS(start, sdBuffer);
  writeSdBufferBlock();
}
#if SD_OTHER_PREFETCH_ENABLED
static void readRomPair_SMS(uint32_t address, uint8_t* buffer) {
  buffer[0] = readByte_SMS(word(address));
  buffer[1] = readByte_SMS(word(address + 1));
}
#endif

void readROM_SMS() {
  sdHostBegin(1);
  changeToStorageRoot();
  // Get name, add extension depending on the system and convert to char array for sd lib
  const char* system = system_sms ? "SMS" : (system_gg ? "GG" : "SG1000");
  const char* extension = system_sms ? "sms" : (system_gg ? "gg" : "sg");
  createFolder(system, "ROM", romName, extension);
  showRomOutputFolder(true);

  printRomSizeLabel();
  showSizeP21_SMS();

  // Open file on sd card
  if (!openNamedRomOutputFile()) {
    fatalSdError();
  }

  // Set default bank size to 16 KiB
  word bankSize = 16384;

  // For carts not using mappers (SG1000 or SMS/GG 32 KiB)
  if ((system_sg1000) || (READ_STATE32(cartSize) == 32768)) {
    bankSize = READ_STATE32(cartSize);
  }

  // Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = (uint32_t)(READ_STATE32(cartSize));
#if OPTION_SD_OTHER_FASTCRC
  SdRomFastStream stream;
#endif
#if OPTION_SD_ROM_WRITE_FAST || OPTION_SD_OTHER_FASTCRC
  SdRomWriteScope scope;
  if (bankSize && !(bankSize & 511U) && !(READ_STATE32(cartSize) % bankSize) &&
      READ_STATE32(cartSize) / bankSize <= 255) {
#if OPTION_SD_OTHER_FASTCRC
    beginSdFastStream(stream, totalProgressBar);
#endif
#if OPTION_SD_ROM_WRITE_FAST
    beginSdRomWrite(scope, totalProgressBar);
#endif
  }
#endif
#if SD_OTHER_PREFETCH_ENABLED
  SdRomPairPipeline pipeline;
  beginSdOtherPrefetch(pipeline, stream, scope);
#endif
  startProgressBar(totalProgressBar);

  for (byte currBank = 0x0; currBank < (READ_STATE32(cartSize) / bankSize); currBank++) {
    // Write current 16KB bank to slot 2 register 0xFFFF
    if (!system_sg1000) {
      writeByte_SMS(0xFFFF, currBank);
    }

    // Blink led
    blinkLED();

    // Read 16KB from slot 2 which starts at 0x8000
#if SD_OTHER_PREFETCH_ENABLED
    pipeline.resetBank(sdBuffer);
#endif
    for (word currBuffer = 0; currBuffer < bankSize; currBuffer += 512) {
#if SD_OTHER_PREFETCH_ENABLED
      if (pipeline.extra) {
        const uint16_t address = ((system_sg1000) || (READ_STATE32(cartSize) == 32768) ? 0 : 0x8000U) + currBuffer;
        if (!pipeline.ready) readBlock_SMS(address, pipeline.data);
        writeSdOtherPrefetch(pipeline, stream, scope, uint32_t(address) + 512UL,
            uint32_t(currBuffer) + 1024UL <= bankSize &&
            uint32_t(address) + 1023UL <= 65535UL, readRomPair_SMS, SD_PAIR_NONE);
      } else
#endif
#if OPTION_SD_OTHER_FASTCRC
      {
        readBlock_SMS(((system_sg1000) || (READ_STATE32(cartSize) == 32768) ? 0 : 0x8000) + currBuffer, sdBuffer);
        writeSdFastStream(stream, scope, sdBuffer, 512, false);
      }
#else
      readSaveBlockR38_SMS(((system_sg1000) || (READ_STATE32(cartSize) == 32768) ? 0 : 0x8000) + currBuffer);
#endif
    }

    // Update progress bar
    processedProgressBar += bankSize;
    drawSdRomProgress(processedProgressBar, totalProgressBar);
  }

  // Close file
#if SD_OTHER_PREFETCH_ENABLED
  finishSdOtherPrefetch(pipeline, stream);
#endif
#if OPTION_SD_OTHER_FASTCRC
  finishSdFastStream(stream, scope);
#elif OPTION_SD_ROM_WRITE_FAST
  finishSdRomWrite(scope);
#else
  closeCurrentFile();
#endif

  // Compare dump checksum with database values
  const char* database = system_sms ? "sms.txt" : (system_gg ? "gg.txt" : "sg1000.txt");
#if OPTION_SD_OTHER_FASTCRC
  if (stream.total) compareCRCWithSource(database, stream.raw, 1, 0, true);
  else
#endif
    compareCRC(database, 0, 1, 0);

#ifdef ENABLE_GLOBAL_LOG
  save_log();
#endif
  sdHostFinish();

  printPressButtonPrompt();
}

//******************************************
//  Read SRAM and save to the SD card
///*****************************************
void readSRAM_SMS() {
  // Get name, add extension and convert to char array for sd lib
  const char* system;

  if (system_gg) {
    system = "GG";
  } else {
    system = "SMS";
  }
  createFolderAndOpenFile(system, "SAVE", romName, "sav");

  // Write the whole 32 KiB
  // When there is only 8 KiB of SRAM, the contents should be duplicated
  word bankSize = 16384;
  for (byte currBank = 0x0; currBank < 2; currBank++) {
    writeByte_SMS(0xFFFC, 0x08 | (currBank << 2));

    // Blink led
    blinkLED();

    // Read 16 KiB from slot 2 which starts at 0x8000
    for (word currBuffer = 0; currBuffer < bankSize; currBuffer += 512) {
      readSaveBlockR38_SMS(0x8000 + currBuffer);
    }
  }
  // Close file
  closeCurrentFile();
  showPressButtonAndUpdate();
}

//**********************************************
//  Read file from SD card and write it to SRAM
//**********************************************
void writeSRAM_SMS() {
  if (false) {
    print_Error(UI_TEXT("DISABLED"));
  } else {
    fileBrowser(FS(FSTRING_SELECT_FILE));

    resetStorageAndAppendPath();

    clearAndPrintFlashLine(UI_TEXT("Restoring from "));
    showFilePathAndUpdate();

    {
      requireSelectedFileForRead();
      // Get SRAM size from file, with a maximum of 32KB
      uint32_t sramSize = currentFileLength();
      if (sramSize > ((uint32_t)32 * (uint32_t)1024)) {
        sramSize = (uint32_t)32 * (uint32_t)1024;
      }
      print_Msg(UI_TEXT("sramSize: "));
      print_Msg(sramSize);
      printBlankLine();
      word bankSize = 16384;
      for (word address = 0x0; address < sramSize; address += 512) {
        byte currBank = address >= bankSize ? 1 : 0;
        word page_address = address - (currBank * bankSize);
        writeByte_SMS(0xFFFC, 0x08 | (currBank << 2));
        // Blink led
        blinkLED();
        readSdBufferBlock();
        for (int x = 0; x < 512; x++) {
          writeByte_SMS(0x8000 + page_address + x, sdBuffer[x]);
        }
      }

      // Close file
      closeCurrentFile();
      showPressButtonAndUpdate();
    }
  }
  resetStorageDirectory();          // root
  filePath[0] = '\0';  // Reset filePath
}
#endif

//******************************************
// End of File
//******************************************

