//******************************************
// NGP MODULE
//******************************************
#ifdef ENABLE_NGP

static const char ngpAppIdLabel[] PROGMEM = "App ID: ";
static const char ngpAppVersionLabel[] PROGMEM = "App version: ";
static const char ngpMenuItem2[] PROGMEM = "Read chip info";
static const char* const menuOptionsNGP[] PROGMEM = { FSTRING_READ_ROM, ngpMenuItem2, FSTRING_SET_SIZE, FSTRING_RESET };

static const char ngpRomItem1[] PROGMEM = "4 Mbits / 512 KB";
static const char ngpRomItem2[] PROGMEM = "8 Mbits / 1 MB";
static const char ngpRomItem3[] PROGMEM = "16 Mbits / 2 MB";
static const char ngpRomItem4[] PROGMEM = "32 Mbits / 4 MB";
static const char* const ngpRomOptions[] PROGMEM = { ngpRomItem1, ngpRomItem2, ngpRomItem3, ngpRomItem4 };

char ngpRomVersion[3];
uint8_t ngpSystemType;
uint8_t manufacturerID;
uint8_t deviceID;

void setup_NGP() {
  // Request 3.3V
  setVoltage(VOLTS_SET_3V3);

  // A0 - A7
  DDRF = 0xff;
  // A8 - A15
  DDRK = 0xff;
  // A16 - A20
  DDRL = 0xff;

  // D0 - D7
  DDRC = 0x00;

  // controls
  // /CE0: PH3
  // /CE1: PH0
  // /OE:  PH6
  // /WE:  PH5
  // PWR:  PH4
  DDRH |= ((1 << 0) | (1 << 3) | (1 << 5) | (1 << 6));
  DDRH &= ~(1 << 4);

  PORTH |= ((1 << 0) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6));

  println_Msg(FS(SharedFlashText::textInitializing));
  display_Update();

  if (getCartInfo_NGP())
    printCartInfo_NGP();
  else
    print_FatalError(F("Cartridge read error"));
}

void ngpMenu() {
  uint8_t mainMenu;

  mainMenu = chooseFlashMenuOption(F("NGP Menu"), menuOptionsNGP, 4);

  switch (mainMenu) {
    case 0:
      changeToStorageRoot();
      readROM_NGP(filePath, FILEPATH_LENGTH);
      changeToStorageRoot();
      break;

    case 1:
      scanChip_NGP();
      break;

    case 2:
      changeSize_NGP();
      break;

    case 3:
      resetArduino();
      break;
  }

  printBlankLine();
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

static void enterAutoselect_NGP() __attribute__((noinline));
static void enterAutoselect_NGP() {
  dataOut();
  writeByte_NGP(0x555, 0xaa);
  writeByte_NGP(0x2aa, 0x55);
  writeByte_NGP(0x555, 0x90);
  dataIn();
}

bool getCartInfo_NGP() {
  uint8_t* tmp;

  // enter autoselect mode
  enterAutoselect_NGP();
  cartSize = 0;

  // get chip manufacturer and device IDs
  manufacturerID = readByte_NGP(0);
  deviceID = readByte_NGP(1);
  tmp = (uint8_t*)&romSize;
  *(tmp + 0) = deviceID;
  *(tmp + 1) = manufacturerID;


  if (romSize == 0xFFFF) return false;
  if (romSize == 0x98AB || romSize == 0x204C) {
    cartSize = 524288;
  } else if (romSize == 0x04C7) {  // Fujitsu FlashMasta
    cartSize = 2097152;
  } else if (manufacturerID == 0x98 || manufacturerID == 0xEC) {
    if (deviceID == 0x2C) cartSize = 1048576;
    if (deviceID == 0x2F) cartSize = 2097152;
  }

  // reset to read mode
  dataOut();
  writeByte_NGP(0x0, 0xf0);

  // confirm NGP cart recognition
  dataIn();
  for (uint32_t addr = 0; addr < 28; addr++)
    sdBuffer[addr] = readByte_NGP(addr);
  const char* licensePrefix = sdBuffer[0] == 'C' ? PSTR("COPYRIGHT") : PSTR(" LICENSED");
  if (memcmp_P(sdBuffer, licensePrefix, 9) != 0 ||
      memcmp_P(sdBuffer + 9, PSTR(" BY SNK CORPORATION"), 19) != 0)
    return false;

  // Preserve the HW3 bus order (low byte, then high byte).
  const byte low = readByte_NGP(0x20);
  const uint16_t appId = (uint16_t(readByte_NGP(0x21)) << 8) | low;
  formatFixedHex(cartID, appId, 4);

  if (appId == 0x0060 || appId == 0x0061 || appId == 0x0069)
    cartSize = 4194304;

  // get app version
  formatFixedHex(ngpRomVersion, readByte_NGP(0x22), 2);

  // get app system compatibility
  ngpSystemType = readByte_NGP(0x23);

  // get app name
  for (uint32_t i = 0; i < 17; i++) {
    romName[i] = readByte_NGP(0x24 + i);

    // replace '/' chars in game name to avoid path errors
    if (romName[i] == '/')
      romName[i] = '_';
  }

  return true;
}

void printCartInfo_NGP() {
  display_Clear();

  println_Msg(F("NGP Cart Info"));

  print_Msg(FS(FSTRING_NAME));
  println_Msg(romName);

  print_Msg(FS(ngpAppIdLabel));
  println_Msg(cartID);

  print_Msg(FS(ngpAppVersionLabel));
  println_Msg(ngpRomVersion);

  print_Msg(F("System: "));
  if (ngpSystemType == 0x0)
    println_Msg(F("NGPMonochrome"));
  else if (ngpSystemType == 0x10)
    println_Msg(F("NGPColor"));
  else
    println_Msg(FS(SharedFlashText::textUnknown));

  printRomSizeLabel();
  if (cartSize == 0) {
    println_Msg(FS(SharedFlashText::textUnknown));
  } else {
    print_Msg((cartSize >> 17));
    println_Msg(F(" Mbits"));
  }

  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

void readROM_NGP(char* outPathBuf, size_t bufferSize) {
  // Set rom size manually if chip ID is unknown
  if (cartSize == 0)
    changeSize_NGP();

  // generate fullname of rom file
  createFolder("NGP", "ROM", romName, "ngp");

  // filling output file path to buffer
  if (outPathBuf != NULL && bufferSize > 0)
    snprintf(outPathBuf, bufferSize, "%s/%s", folder, fileName);

  printAndIncrementFolder(true);

  // open file on sdcard
  if (!openNamedOutputFile())
    fatalCreateFileError();

  // back to read mode
  dataOut();
  writeByte_NGP(0x0, 0xf0);

  // read rom
  dataIn();
  uint32_t progress = 0;
  startProgressBar(cartSize);
  for (uint32_t addr = 0; addr < cartSize; addr += 512) {
    // blink LED
    if ((addr & ((1 << 14) - 1)) == 0)
      blinkLED();

    // read block
    for (uint32_t i = 0; i < 512; i++)
      sdBuffer[i] = readByte_NGP(addr + i);

    writeSdBufferBlock();
    progress += 512;
    draw_progressbar(progress, cartSize);
  }

  closeCurrentFile();
}

static void printReportLabelLine_NGP(const __FlashStringHelper* label, const char* value) __attribute__((noinline));
static void printReportLabelLine_NGP(const __FlashStringHelper* label, const char* value) {
  myFile.print(label);
  myFile.println(value);
}

void scanChip_NGP() {void scanChip_NGP() {
  display_Clear();

  // generate name of report file
  createFolder("NGP", "ROM", romName, "txt");

  print_Msg(F("Saving chip report to "));
  print_Msg(folder);
  println_Msg(FS(SharedFlashText::pathEllipsis));
  display_Update();

  // open file on sdcard
  if (!openNamedOutputFile())
    fatalCreateFileError();

  // write new folder number back to EEPROM
  foldern++;
  EEPROM_writeAnything(0, foldern);

  // write software info to report file
  printReportLabelLine_NGP(F("Name: "), romName);
  printReportLabelLine_NGP(FS(ngpAppIdLabel), cartID);
  printReportLabelLine_NGP(FS(ngpAppVersionLabel), ngpRomVersion);
  myFile.println();

  // write chip info to report file
  char hexId[3];
  printReportLabelLine_NGP(F("Chip manufacturer ID : 0x"), utoa(manufacturerID, hexId, 16));
  printReportLabelLine_NGP(F("Chip device ID : 0x"), utoa(deviceID, hexId, 16));
  myFile.println();

  if (cartSize == 0)
    myFile.println(F("Cart size unknown"));
  else {
    // enter autoselect mode
    enterAutoselect_NGP();
    uint32_t addrMax;
    uint8_t sectorID = 0;

    // For 32Mbits carts, skip the 2nd 16Mbits chip
    if (cartSize == 4194304) {
      myFile.println(F("Warning: this cart is 32Mbits. Only the first 16Mbits chip will be scanned."));
      myFile.println();
      addrMax = 2097152;
    } else
      addrMax = cartSize;

    myFile.println(F("Sector | Start address | Status"));

    // browse sectors
    for (uint32_t addr = 0; addr < addrMax; addr += 0x1000) {

      const uint32_t remaining = addrMax - addr;
      if ((uint16_t)addr == 0 || remaining == 0x8000UL || (remaining & ~0x2000UL) == 0x4000UL) {

        char hexAddress[9];
        myFile.print('#');
        myFile.print(sectorID, DEC);
        myFile.print(F(" | 0x"));
        myFile.print(ultoa(addr, hexAddress, 16));
        myFile.print(F(" | "));

        // check the protection status
        static const char unprotectedLabel[] PROGMEM = "unprotected";
        const char* status = readByte_NGP(addr + 0x2) == 0 ? unprotectedLabel : unprotectedLabel + 2;
        myFile.println(FS(status));

        sectorID += 1;
      }
    }
    closeCurrentFile();
    writeByte_NGP(0x00, 0xf0);
  }
}

void changeSize_NGP() {
  unsigned char ngpRomMenu;

  // Copy menuOptions out of progmem
  convertPgm(ngpRomOptions, 4);
  ngpRomMenu = chooseMenuOption(FS(SharedFlashText::textSelectRomSizeShort), 4);

  // wait for user choice to come back from the question box menu
  switch (ngpRomMenu) {
    case 0: cartSize = 524288; break;
    case 1: cartSize = 1048576; break;
    case 2: cartSize = 2097152; break;
    case 3: cartSize = 4194304; break;
  }
}

void writeByte_NGP(uint32_t addr, uint8_t data) {
  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x1f;
  PORTC = data;

  // which chip to select
  // 0x000000 - 0x1fffff -> /CE0
  // 0x200000 - 0x3fffff -> /CE1
  data = (addr & 0x00200000 ? (1 << 0) : (1 << 3));

  PORTH &= ~data;
  PORTH &= ~(1 << 5);
  NOP;

  PORTH |= data;
  PORTH |= (1 << 5);
  NOP;
  NOP;
}

uint8_t readByte_NGP(uint32_t addr) {
  uint8_t data;

  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x1f;

  // which chip to select
  // 0x000000 - 0x1fffff -> /CE0
  // 0x200000 - 0x3fffff -> /CE1
  data = (addr & 0x00200000 ? (1 << 0) : (1 << 3));

  PORTH &= ~data;
  PORTH &= ~(1 << 6);
  NOP;
  NOP;
  NOP;

  data = PINC;

  PORTH |= data;
  PORTH |= (1 << 6);

  return data;
}

#endif
//******************************************
// End of File
//******************************************
