//******************************************
// SEGA MEGA DRIVE MODULE
//******************************************
// Writes to Sega CD Backup RAM Cart require an extra wire from MRES (B02) to VRES (B27)
#ifdef ENABLE_MD

/******************************************
   Variables
 *****************************************/
unsigned long sramEnd;
word eepSize;
word addrhi;
word addrlo;
word chksum;
boolean is32x = 0;
boolean isSVP = 0;
#if (!defined(ENABLE_FLASH8) && defined(ENABLE_FLASH))
unsigned long flashSize;
unsigned long blank;
#endif
#ifdef ENABLE_FLASH
unsigned long flashSizeCFI[] = {0, 0};
unsigned long totalFlashSizeCFI = 0;
unsigned long chipIdLowCFI[] = {0, 0};
unsigned long chipIdHighCFI[] = {0, 0};
byte totalChipsCFI = 0;
#endif

//***********************************************
// EEPROM SAVE TYPES
// 1 = Acclaim Type 1    [24C02]
// 2 = Acclaim Type 2    [24C02/24C16/24C65]
// 3 = Capcom/SEGA       [24C01]
// 4 = EA                [24C01]
// 5 = Codemasters       [24C08/24C16/24C65]
//***********************************************
byte eepType;

//*********************************************************
// SERIAL EEPROM LOOKUP TABLE
// Format = {chksum, eepType | eepSize}
// chksum is located in ROM at 0x18E (0xC7)
// eepType and eepSize are combined to conserve memory
//*********************************************************
const byte MDSize[] PROGMEM = { 1, 2, 4, 8, 12, 16, 20, 24, 32, 40, 72, 120 };

static const uint16_t eepChecksums[] PROGMEM = {
  0x5B9F,  // NBA Jam (J)
  0x694F,  // NBA Jam (UE) (Rev 0)
  0xBFA9,  // NBA Jam (UE) (Rev 1)
  0x16B2,  // Blockbuster World Videogame Championship II (U)   [NO HEADER SAVE DATA]
  0xCC3F,  // NBA Jam Tournament Edition (W) (Rev 0)            [NO HEADER SAVE DATA]
  0x8AE1,  // NBA Jam Tournament Edition (W) (Rev 1)            [NO HEADER SAVE DATA]
  0xDB97,  // NBA Jam Tournament Edition 32X (W)
  0x7651,  // NFL Quarterback Club (W)
  0xDFE4,  // NFL Quarterback Club 32X (W)
  0x3DE6,  // NFL Quarterback Club '96 (UE)
  0xCB78,  // Frank Thomas Big Hurt Baseball (UE)
  0x6DD9,  // College Slam (U)
  0xAD23,  // Mega Man:  The Wily Wars (E)
  0xEA80,  // Rockman Megaworld (J)
  0x760F,  // Evander "Real Deal" Holyfield Boxing (JU)
  0x95E7,  // Greatest Heavyweights of the Ring (E)
  0x0000,  // Greatest Heavyweights of the Ring (J)             [BLANK CHECKSUM 0000]
  0x7270,  // Greatest Heavyweights of the Ring (U)
  0xBACC,  // Honoo no Toukyuuji Dodge Danpei (J)
  0xB939,  // MLBPA Sports Talk Baseball (U)                    [BAD HEADER SAVE DATA]
  0x487C,  // Ninja Burai Densetsu (J)
  0x740D,  // Wonder Boy in Monster World (B)
  0x0278,  // Wonder Boy in Monster World (J)
  0x9D79,  // Wonder Boy in Monster World (UE)
  0x8512,  // Bill Walsh College Football (UE)                  [BAD HEADER SAVE DATA]
  0xA107,  // John Madden Football '93 (UE)                     [NO HEADER SAVE DATA]
  0x246A,  // John Madden Football '93 (U) (EA Sports)          [NO HEADER SAVE DATA]
  0x5807,  // John Madden Football '93 Championship Edition (U) [NO HEADER SAVE DATA]
  0x2799,  // NHLPA Hockey '93 (UE) (Rev 0)                     [NO HEADER SAVE DATA]
  0xFA57,  // NHLPA Hockey '93 (UE) (Rev 1)                     [NO HEADER SAVE DATA]
  0x8B9F,  // Rings of Power (UE)                               [NO HEADER SAVE DATA]
  0x7E65,  // Brian Lara Cricket (E)                            [NO HEADER SAVE DATA]
  0x9A5C,  // Brian Lara Cricket 96 (E) (Rev 1.0)               [NO HEADER SAVE DATA]
  0xC4EE,  // Brian Lara Cricket 96 (E) (Rev 1.1)               [NO HEADER SAVE DATA]
  0x7E50,  // Micro Machines 2 (E) (J-Cart)                     [NO HEADER SAVE DATA]
  0x165E,  // Micro Machines '96 (E) (J-Cart) (Rev 1.0/1.1)     [NO HEADER SAVE DATA]
  0x168B,  // Micro Machines Military (E) (J-Cart)              [NO HEADER SAVE DATA]
  0x12C1,  // Shane Warne Cricket (E)                           [NO HEADER SAVE DATA]
};

struct MdEepromGroup { uint8_t end; uint16_t settings; };
static const MdEepromGroup eepGroups[] PROGMEM = {
  {3, 0x101},
  {9, 0x102},
  {10, 0x802},
  {12, 0x2002},
  {24, 0x83},
  {31, 0x84},
  {32, 0x405},
  {34, 0x2005},
  {36, 0x805},
  {37, 0x405},
  {38, 0x2005},
};
word eepdata;

// CD BACKUP RAM
unsigned long bramSize = 0;

// REALTEC MAPPER
boolean realtec = 0;

#if defined(ENABLED_CONFIG)

int segaSram16bit = 0;

#else /* !ENABLED_CONFIG */

#ifndef OPTION_MD_DEFAULT_SAVE_TYPE
#define OPTION_MD_DEFAULT_SAVE_TYPE 0
#endif /* !OPTION_MD_DEFAULT_SAVE_TYPE */

int segaSram16bit = OPTION_MD_DEFAULT_SAVE_TYPE;

#endif /* ENABLED_CONFIG */

//*****************************************
// SONIC & KNUCKLES LOCK-ON MODE VARIABLES
// SnKmode :
// 0 = Not Sonic & Knuckles
// 1 = Only Sonic & Knucles
// 2 = Sonic & Knucles + Sonic1
// 3 = Sonic & Knucles + Sonic2
// 4 = Sonic & Knucles + Sonic3
// 5 = Sonic & Knucles + Other game
//*****************************************
static byte SnKmode = 0;
static unsigned long cartSizeLockon;
static unsigned long cartSizeSonic2 = 262144;
static word chksumLockon;
static word chksumSonic2 = 0x0635;

/******************************************
   Configuration
 *****************************************/
#if defined(use_md_conf) && !defined(ENABLE_CONFIG)

#warning "DEPRECATED: use_md_conf is deprecated. You should use ENABLE_CONFIG instead."

void mdLoadConf() {
  if (myFile.open("mdconf.txt", O_READ)) {
    char line[64];
    unsigned int n;
    unsigned int i;
    while ((n = myFile.fgets(line, sizeof(line) - 1)) > 0) {
      // preprocess
      for (i = 0; i < n; i++) {
        if (line[i] == ';') {
          // comments
          line[i] = '\0';
          n = i;
          break;
        } else if (line[i] == '\n' || line[i] == '\r') {
          // EOL
          line[n] = '\0';
          n = i;
          break;
        }
      }
      //print_Msg(F("read line: "));
      //println_Msg(line);
      if (line[0] == '[') {
        char* name;
        char* value;
        i = 1;
        name = line + i;
        for (; i < sizeof(line); i++) {
          if (line[i] == ']') {
            line[i] = '\0';
            i++;
            break;
          }
        }
        if (line[i] != '\0') {
          for (; i < sizeof(line); i++) {
            if (line[i] != ' ') {
              value = line + i;
              i++;
              break;
            }
          }
          for (; i < sizeof(line) && line[i] != '\0'; i++) {
            if (line[i] == ' ') {
              line[i] = '\0';
              break;
            }
          }
        }
        //print_Msg(F("read name: "));
        //println_Msg(name);
        //print_Msg(F("value: "));
        //println_Msg(value);
        if (!strcmp_P(name, PSTR("segaSram16bit"))) {
          // Retrode compatible setting
          // [segaSram16bit] 1   ; 0=no, 1=yes, 2=y+large
          // 0: Output each byte once. Not supported by most emulators.
          // 1: Duplicate each byte. Usable by Kega Fusion.
          // 2: Duplicate each byte. Pad with 0xFF so that the file size is 64KB.
          segaSram16bit = atoi(value);
          if (segaSram16bit != 0 && segaSram16bit != 1 && segaSram16bit != 2) {
            segaSram16bit = DEFAULT_VALUE_SAVE_TYPE;
          }
          print_Msg(F("segaSram16bit: "));
          println_Msg(segaSram16bit);
        }
      }
    }
    closeCurrentFile();
  }
}
#endif

void pulse_clock(int n) {
  for (int i = 0; i < n; i++)
    PORTH ^= (1 << 1);
}

/******************************************
   Menu
 *****************************************/
// MD menu items
static const char MDMenuItem2[] PROGMEM = "SegaCD RamCart";
static const char MDMenuItem4[] PROGMEM = "Flash CFI";
static const char* const menuOptionsMD[] PROGMEM = { SharedFlashText::textGameCartridge, MDMenuItem2, SharedFlashText::textFlashRepro, MDMenuItem4, FSTRING_RESET };

// Cart menu items
static const char* const menuOptionsMDCart[] PROGMEM = { FSTRING_READ_ROM, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, SharedFlashText::textForceRomSize, FSTRING_REFRESH_CART, FSTRING_RESET };

// Sega CD Ram Backup Cartridge menu items
static const char SCDMenuItem1[] PROGMEM = "Read Backup RAM";
static const char SCDMenuItem2[] PROGMEM = "Write Backup RAM";
static const char* const menuOptionsSCD[] PROGMEM = { SCDMenuItem1, SCDMenuItem2, FSTRING_RESET };

// Sega start menu
static void prepareCartP21_MD() __attribute__((noinline));
static void prepareCartP21_MD() {
  clearAndUpdateDisplay();
  setup_MD();
}

void mdMenu() {
  // create menu with title and 4 options to choose from
  unsigned char mdDev;
  // Copy menuOptions out of progmem
  mdDev = chooseFlashMenuOption(FS(SharedFlashText::textSelectMDDevice), menuOptionsMD, 5);

  // wait for user choice to come back from the question box menu
  switch (mdDev) {
    case 0:
    case 1:
      prepareCartP21_MD();
      mode = mdDev == 0 ? CORE_MD_CART : CORE_SEGA_CD;
      break;

#ifdef ENABLE_FLASH
    case 2:
      prepareCartP21_MD();
      mode = CORE_MD_CART;
      // Change working dir to root
      browseRootFileAndClear();
      // Setting CS(PH3) LOW
      PORTH &= ~(1 << 3);

      // ID flash
      resetFlash_MD();
      idFlash_MD();
      resetFlash_MD();
      if (flashid == 0xC2F1) {
        println_Msg(FS(SharedFlashText::textMX29F1610Detected));
        flashSize = 2097152;
      } else if (flashid == 0x017E) {
        println_Msg(F("S29GL064N detected"));
        flashSize = 4194304;
      } else {
        print_Msg(FS(SharedFlashText::textFlashID));
        println_Msg(flashid_str);
        print_FatalError(F("Error: Unknown flashrom"));
      }
      println_Msg("Erasing...");
      display_Update();
      eraseFlash_MD();
      resetFlash_MD();
      blankcheck_MD();
      if (flashid == 0xC2F1)
        write29F1610_MD();
      else if (flashid == 0x017E)
        write29GL_MD();
      resetFlash_MD();
      delay(1000);
      resetFlash_MD();
      delay(1000);
      println_Msg("Verifying...");
      verifyFlash_MD();
      // Set CS(PH3) HIGH
      PORTH |= (1 << 3);
      // Prints string out of the common strings array either with or without newline
      promptAndWaitForButton();
      break;

    case 3:
      prepareCartP21_MD();
      mode = CORE_MD_CART;
      // Change working dir to root
      browseRootFileAndClear();
      appendSelectedFilePath();
      // Setting CS(PH3) LOW
      PORTH &= ~(1 << 3);
      display_Clear();
      // Ensure the SRAM is not enabled
      enableSram_MD(0);
      identifyFlashCFI_MD();
      eraseFlashCFI_MD();
      writeCFI_MD();
      resetFlashCFI_MD();
      delay(1000);
      display_Clear();
      println_Msg(FS(SharedFlashText::textVerifying));
      verifyFlashCFI_MD();
      // Set CS(PH3) HIGH
      PORTH |= (1 << 3);
      // Prints string out of the common strings array either with or without newline
      promptAndWaitForButton();
      break;

#endif

    case 4:
      resetArduino();
      break;

    default:
      print_MissingModule();  // does not return
  }
}

void mdCartMenu() {
  // create menu with title and 6 options to choose from
  unsigned char mainMenu;
  // Copy menuOptions out of progmem
  mainMenu = chooseFlashMenuOption(FS(SharedFlashText::textMEGADRIVEReader), menuOptionsMDCart, 6);

  // wait for user choice to come back from the question box menu
  if (mainMenu <= 3) display_Clear();
  switch (mainMenu) {
    case 0:

      // common ROM read fail state: no cart inserted - tends to report impossibly large cartSize
      // largest known game so far is supposedly "Paprium" at 10MB, so cap sanity check at 16MB
      sdHostBegin(1);
      if (cartSize != 0 && cartSize <= 16777216) {
        // Change working dir to root
        changeToStorageRoot();
        if (realtec) {
          readRealtec_MD();
        } else {
#if OPTION_SD_OTHER_FASTCRC
          SdRomFastStream stream;
          readROM_MD(stream);
          if (stream.total) compareCRCWithSource("md.txt", stream.raw, 1, 0, true);
          else
#else
          readROM_MD();
#endif
          // Calculate and compare CRC32 with database
          if (is32x)
            //database, crcString, renamerom, offset
            compareCRC("32x.txt", 0, 1, 0);
          else
            compareCRC("md.txt", 0, 1, 0);
        }
      } else {
        print_Error(F("Cart has no ROM"));
      }
#ifdef ENABLE_GLOBAL_LOG
      save_log();
#endif
      sdHostFinish();
      break;

    case 1:
    case 2:
      if (mainMenu == 1) sdHostBegin(2);
      if ((saveType == 1) || (saveType == 2) || (saveType == 3)) {
        changeToStorageRoot();
        if (mainMenu == 1) {
          println_Msg(F("Reading Sram..."));
          display_Update();
          enableSram_MD(1);
          readSram_MD();
          enableSram_MD(0);
        } else {
          fileBrowser(FS(SharedFlashText::textSelectSrmFile));
          display_Clear();
          enableSram_MD(1);
          writeSram_MD();
          writeErrors = verifySram_MD();
          enableSram_MD(0);
          if (writeErrors == 0) {
            println_Msg(FS(SharedFlashText::textSramVerifiedOK));
            display_Update();
          } else {
            showVerificationErrorCount(writeErrors);
          }
        }
      } else if (saveType == 4) {
        if (mainMenu == 1) {
          readEEP_MD();
        } else {
          fileBrowser(FS(SharedFlashText::textSelectEepFile));
          display_Clear();
          writeEEP_MD();
        }
      } else {
        print_Error(FS(SharedFlashText::textCartHasNoSave));
      }
      if (mainMenu == 1) sdHostFinish();
      break;

    case 3:
      force_cartSize_MD();
      break;

    case 4:
      // For multi-game carts
      // Set reset pin to output (PH0)
      DDRH |= (1 << 0);
      // Switch RST(PH0) to LOW
      PORTH &= ~(1 << 0);

      showResettingAndUpdate();
      delay(3000);  // wait 3 secs to switch to next game
      resetArduino();
      break;

    case 5:
      // Reset
      resetArduino();
      break;
  }
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

void segaCDMenu() {
  // create menu with title and 3 options to choose from
  unsigned char scdMenu;
  // Copy menuOptions out of progmem
  scdMenu = chooseFlashMenuOption(F("SEGA CD RAM"), menuOptionsSCD, 3);

  // wait for user choice to come back from the question box menu
  switch (scdMenu) {
    case 0:
    case 1:
      display_Clear();
      if (bramSize > 0) {
        if (scdMenu == 0) {
          readBram_MD();
        } else {
          fileBrowser(F("Select brm file"));
          display_Clear();
          writeBram_MD();
        }
      } else {
        print_Error(FS(SharedFlashText::textNotCDBackupRAMCart));
      }
      break;

    case 2:
      // Reset
      resetArduino();
      break;
  }
  blankLineAndWaitForButton();
}

/******************************************
   Setup
 *****************************************/
void setup_MD() {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

#if defined(ENABLE_CONFIG)
  segaSram16bit = configGetLong(F("md.saveType"));
#elif defined(use_md_conf)
  mdLoadConf();
#endif /*ENABLE_CONFIG*/

  // Set Address Pins to Output
  //A0-A7
  DDRF = 0xFF;
  //A8-A15
  DDRK = 0xFF;
  //A16-A23
  DDRL = 0xFF;

  // Set Control Pins to Output RST(PH0) CLK(PH1) CS(PH3) WRH(PH4) WRL(PH5) OE(PH6)
  DDRH |= (1 << 0) | (1 << 1) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6);

  // Set TIME(PJ0), AS(PJ1) to Output
  DDRJ |= (1 << 0) | (1 << 1);

  //set ASEL(PG5) to Output
  DDRG |= (1 << 5);

  // Set Data Pins (D0-D15) to Input
  DDRC = 0x00;
  DDRA = 0x00;

  // Setting RST(PH0) CS(PH3) WRH(PH4) WRL(PH5) OE(PH6) HIGH
  PORTH |= (1 << 0) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6);

  // Setting TIME(PJ0) AS(PJ1) HIGH
  PORTJ |= (1 << 0) | (1 << 1);

  // setting ASEL(PG5) HIGH
  PORTG |= (1 << 5);

  delay(200);

  // Print all the info
  getCartInfo_MD();
}

/******************************************
   I/O Functions
 *****************************************/

/******************************************
  Low level functions
*****************************************/
void writeWord_MD(unsigned long myAddress, word myData) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;
  PORTC = myData;
  PORTA = (myData >> 8) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t");

  // Switch WR(PH5) to LOW
  PORTH &= ~(1 << 5);
  // Setting CS(PH3) LOW
  PORTH &= ~(1 << 3);

  // Leave WR low for at least 200ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Setting CS(PH3) HIGH
  PORTH |= (1 << 3);
  // Switch WR(PH5) to HIGH
  PORTH |= (1 << 5);

  // Leave WR high for at least 50ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

word readWord_MD(unsigned long myAddress) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  NOP;

  // Setting CS(PH3) LOW
  PORTH &= ~(1 << 3);
  // Setting OE(PH6) LOW
  PORTH &= ~(1 << 6);
  // Setting AS(PJ1) LOW
  PORTJ &= ~(1 << 1);
  // Setting ASEL(PG5) LOW
  PORTG &= ~(1 << 5);
  // Pulse CLK(PH1), needed for SVP enhanced carts
  pulse_clock(10);

  // most MD ROMs are 200ns, comparable to SNES > use similar access delay of 6 x 62.5 = 375ns
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;

  // Read
  word tempWord = ((PINA & 0xFF) << 8) | (PINC & 0xFF);

  // Setting CS(PH3) HIGH
  PORTH |= (1 << 3);
  // Setting OE(PH6) HIGH
  PORTH |= (1 << 6);
  // Setting AS(PJ1) HIGH
  PORTJ |= (1 << 1);
  // Setting ASEL(PG5) HIGH
  PORTG |= (1 << 5);
  // Pulse CLK(PH1), needed for SVP enhanced carts
  pulse_clock(10);

  // these 6x nop delays have been here before, unknown what they mean
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;

  return tempWord;
}

void writeFlash_MD(unsigned long myAddress, word myData) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;
  PORTC = myData;
  PORTA = (myData >> 8) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t");

  // Switch WE(PH5) to LOW
  PORTH &= ~(1 << 5);

  // Leave WE low for at least 60ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WE(PH5)to HIGH
  PORTH |= (1 << 5);

  // Leave WE high for at least 50ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

word readFlash_MD(unsigned long myAddress) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  __asm__("nop\n\t");

  // Setting OE(PH6) LOW
  PORTH &= ~(1 << 6);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Read
  word tempWord = ((PINA & 0xFF) << 8) | (PINC & 0xFF);

  __asm__("nop\n\t");

  // Setting OE(PH6) HIGH
  PORTH |= (1 << 6);
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  return tempWord;
}

// Switch data pins to write
void dataOut_MD() {
  DDRC = 0xFF;
  DDRA = 0xFF;
}

// Switch data pins to read
void dataIn_MD() {
  DDRC = 0x00;
  DDRA = 0x00;
  // Enable Internal Pullups (needed for games like Batman Forever that are open bus with random bytes on the last 1MB, so we get a clean 0xFF padding)
  PORTC = 0xFF;
  PORTA = 0xFF;
}

/******************************************
  MEGA DRIVE functions
*****************************************/
byte copyToRomName_MD(char* output, const byte* input, byte length) {
  byte myLength = 0;

  for (byte i = 0; i < 48; i++) {
    if (((input[i] >= '0' && input[i] <= '9') || (input[i] >= 'A' && input[i] <= 'z')) && myLength < length) {
      output[myLength++] = input[i];
    }
  }

  return myLength;
}

enum MdSizeGroup : uint8_t {
  size64To500000,
  size64ToEAF2F4,
  size64ToEA0000,
  size48To400000,
  size32Keep,
  size24To200000,
  size16To400000,
  size16To200000,
  size12To100000,
  size8To200000,
  size8To100000,
  size8Keep,
  size4To100000,
  size2To100000
};
static const struct {
  uint8_t original64KiB;
  uint8_t corrected64KiB;  // 0xFF denotes the unaligned 0xEAF2F4-byte image.
} mdSizeGroups[] PROGMEM = {
  {64, 80},
  {64, 0xFF},
  {64, 234},
  {48, 64},
  {32, 0},
  {24, 32},
  {16, 64},
  {16, 32},
  {12, 16},
  {8, 32},
  {8, 16},
  {8, 0},
  {4, 16},
  {2, 16},
};
// First entries have a replacement checksum at the same index.
static const uint16_t mdReplacementChecksums[] PROGMEM = {
  0x9877, 0x56A0, 0x603A, 0x6965, 0x0694, 0x8473, 0x5613, 0xF204, 0xC751, 0xE1AA, 0x97CD, 0x53B9, 0xD074, 0xCEE0
};
static const uint16_t mdFixChecksums[] PROGMEM = {
  0x2078,  // Dynamite Headdy (USA, Europe)
  0xAE95,  // Winter Olympic Games (USA)
  0xCDF5,  // Life on Mars (Aftermarket)
  0xF85F,  // Metal Dragon (Aftermarket)
  0x4581,  // True Galactic Mission (Aftermarket)
  0x06C1,  // Madden NFL 98 (USA)
  0x5B3A,  // NHL 98 (USA)
  0xD07D,  // Zero Wing (Japan)
  0xC422,  // Jeopardy! (USA)
  0x0C6A,  // Monopoly (USA)
  0xA760,  // Gain Ground (USA)
  0x1404,  // Wonder Boy III - Monster Lair (Japan, Europe) (En)
  0x7E50,  // Micro Machines 2 - Turbo Tournament (Europe)
  0x168B,  // Micro Machines - Military (Europe)
  0xCE25,  // Super Street Fighter 2 (J) 40Mbit
  0xE41D,  // Super Street Fighter 2 (E) 40Mbit
  0xE017,  // Super Street Fighter 2 (U) 40Mbit
  0x0000,  // Demons of Asteborg v1.0 (W) 120Mbit
  0xBCBF,  // Demons of Asteborg v1.1 (W) 120Mbit
  0x6E1E,  // Demons of Asteborg v1.11 (W) 120Mbit
  0xBC5F,  // Batman Forever (World)
  0x3CDD,  // Donald in Maui Mallard (Brazil) (En)
  0x44AD,  // Donald in Maui Mallard (Europe) (Rev A)
  0x2D9A,  // Foreman for Real (World)
  0x5648,  // Justice League Task Force (World)
  0x0A29,  // Mega 6 Vol. 3 (Europe)
  0x7651,  // NFL Quarterback Club (World)
  0x74CA,  // WWF RAW (World)
  0xFFE2,  // Cannon Fodder (Europe)
  0xF418,  // Chaos Engine, The (Europe)
  0xF71D,  // Fatal Fury (Europe, Korea) (En)
  0xA884,  // Flashback (Europe) (En,Fr)
  0x7D68,  // Flashback - The Quest for Identity (USA) (En,Fr)
  0x030D,  // Shining Force (Europe)
  0xE975,  // Shining Force (USA)
  0x9D79,  // Wonder Boy in Monster World (USA, Europe)
  0x95C9,  // Zero Wing (Europe)
  0x9144,  // Zoop (Europe)
  0xB8D4,  // Zoop (USA)
  0x8BC6,  // Pac-Attack (USA)
  0xB344,  // Pac-Panic (Europe)
};
// Low nibble for the even key, high nibble for the odd key.
static_assert(size2To100000 < 16, "Group indices must fit in a nibble");
static const byte mdFixGroupPairs[] PROGMEM = {
  size32Keep | (size32Keep << 4),
  size16To400000 | (size16To200000 << 4),
  size16To400000 | (size8To200000 << 4),
  size8To200000 | (size8To100000 << 4),
  size8Keep | (size8Keep << 4),
  size8Keep | (size8Keep << 4),
  size2To100000 | (size2To100000 << 4),
  size64To500000 | (size64To500000 << 4),
  size64To500000 | (size64ToEAF2F4 << 4),
  size64ToEA0000 | (size64ToEA0000 << 4),
  size48To400000 | (size48To400000 << 4),
  size48To400000 | (size48To400000 << 4),
  size48To400000 | (size48To400000 << 4),
  size48To400000 | (size48To400000 << 4),
  size24To200000 | (size24To200000 << 4),
  size24To200000 | (size24To200000 << 4),
  size24To200000 | (size24To200000 << 4),
  size24To200000 | (size12To100000 << 4),
  size8To100000 | (size8To100000 << 4),
  size8To100000 | (size4To100000 << 4),
  size4To100000 | (size32Keep << 4),
};
static_assert(sizeof(mdFixGroupPairs) == (sizeof(mdFixChecksums)/sizeof(mdFixChecksums[0]) + 1)/2, "Each key needs a group");

void applyMdSizeFixes() {
  for (uint8_t i = 0; i < sizeof(mdFixChecksums) / sizeof(mdFixChecksums[0]); ++i) {
    if (chksum != pgm_read_word(&mdFixChecksums[i])) continue;
    const byte pair = pgm_read_byte(&mdFixGroupPairs[i / 2]);
    const auto& sizes = mdSizeGroups[(i & 1) ? pair >> 4 : pair & 15];
    if (cartSize != ((uint32_t)pgm_read_byte(&sizes.original64KiB) << 16)) continue;
    if (i < sizeof(mdReplacementChecksums) / sizeof(mdReplacementChecksums[0]))
      chksum = pgm_read_word(&mdReplacementChecksums[i]);
    const uint8_t units = pgm_read_byte(&sizes.corrected64KiB);
    const uint32_t size = units == 0xFF ? 0xEAF2F4UL : (uint32_t(units) << 16);
    if (size) cartSize = size;
    break;
  }
}

struct MdPrefixPool {
  char s0[sizeof("SF-001")];
  char s1[sizeof("SF-002")];
  char s2[sizeof("GM 10101010")];
  char s3[sizeof("MU REMUTE01")];
  char s4[sizeof("GM REMUTE02")];
  char s5[sizeof("GM HHARVYSG")];
  char s6[sizeof("GM T-107036")];
  char s7[sizeof("GM 00000000-43")];
  char s8[sizeof("GM 00000000-00")];
  char s9[sizeof("GM 00000005-00")];
  char s10[sizeof("GM T-574323-00")];
  char s11[sizeof("GM MK-0000 -00")];
  char s12[sizeof("GM CSET0001-02")];
  char s13[sizeof("1774          ")];
  char s14[sizeof("JN-20160131-03")];
};
static_assert(sizeof(MdPrefixPool) <= 256, "Offsets must fit in one byte");
static const MdPrefixPool mdPrefixes PROGMEM = {
  "SF-001",
  "SF-002",
  "GM 10101010",
  "MU REMUTE01",
  "GM REMUTE02",
  "GM HHARVYSG",
  "GM T-107036",
  "GM 00000000-43",
  "GM 00000000-00",
  "GM 00000005-00",
  "GM T-574323-00",
  "GM MK-0000 -00",
  "GM CSET0001-02",
  "1774          ",
  "JN-20160131-03",
};
static const struct {
  uint8_t prefixOffset;
  uint16_t checksum, correctedChecksum;
  uint8_t sizeIn64KiB;
} mdIdFixes[] PROGMEM = {
  {offsetof(MdPrefixPool, s0), 0x3E08, 0x3E08, 64},  // Beggar Prince (Rev 1)
  {offsetof(MdPrefixPool, s1), 0x12B0, 0x45C6, 0},  // Legend of Wukong
  {offsetof(MdPrefixPool, s2), 0xC439, 0x21B0, 16},  // YM2612 Instrument Editor
  {offsetof(MdPrefixPool, s3), 0x0000, 0xB55C, 64},  // Technoptimistic
  {offsetof(MdPrefixPool, s4), 0x0000, 0x5426, 64},  // Decoder
  {offsetof(MdPrefixPool, s5), 0x0000, 0xD9D2, 16},  // Handy Harvy
  {offsetof(MdPrefixPool, s6), 0x0000, 0xAA28, 0},  // Jim Power - The Lost Dimension in 3D
  {offsetof(MdPrefixPool, s7), 0x0000, 0x921B, 64},  // mikeyeldey95
  {offsetof(MdPrefixPool, s8), 0x1E0C, 0xE7E5, 64},  // Enryuu Seiken Xiao-Mei
  {offsetof(MdPrefixPool, s8), 0x6BD5, 0x1FEA, 64},  // Life on Earth - Reimagined
  {offsetof(MdPrefixPool, s9), 0x9F34, 0xA094, 64},  // Sasha Darko's Sacred Line I
  {offsetof(MdPrefixPool, s9), 0x0E9B, 0x6B4B, 64},  // Sasha Darko's Sacred Line II
  {offsetof(MdPrefixPool, s10), 0xAEDD, 0xAEDD, 64},  // Sasha Darko's Sacred Line (Watermelon Release)
  {offsetof(MdPrefixPool, s11), 0xC536, 0xFAB1, 32},  // Kromasphere
  {offsetof(MdPrefixPool, s12), 0x0000, 0xE3A9, 0},  // YM2017
  {offsetof(MdPrefixPool, s13), 0x0000, 0x6E34, 64},  // The Curse of Illmore Bay
  {offsetof(MdPrefixPool, s14), 0x0000, 0x8040, 64},  // Coffee Crisis
};

static bool mdIdHasPrefix(const char* id, const char* prefix) {
  for (;;) {
    const char expected = pgm_read_byte(prefix++);
    if (!expected) return true;
    if (*id++ != expected) return false;
  }
}

void applyMdIdFixes(const char* id) {
  for (const auto& fix : mdIdFixes) {
    if (chksum != pgm_read_word(&fix.checksum)) continue;
    const char* prefix = reinterpret_cast<const char*>(&mdPrefixes) + pgm_read_byte(&fix.prefixOffset);
    if (!mdIdHasPrefix(id, prefix)) continue;
    chksum = pgm_read_word(&fix.correctedChecksum);
    const byte units = pgm_read_byte(&fix.sizeIn64KiB);
    if (units) cartSize = (uint32_t)units << 16;
  }
}

static void showUnknownSramBase_MD(word sramType) __attribute__((noinline, noreturn));
static void showUnknownSramBase_MD(word sramType) {
  print_Msg(F("sramType: "));
  print_Msg_PaddedHex16(sramType);
  printBlankLine();
  print_Msg(F("sramBase: "));
  print_Msg_PaddedHex32(sramBase);
  printBlankLine();
  print_Msg(F("sramEnd: "));
  print_Msg_PaddedHex32(sramEnd);
  printBlankLine();
  print_FatalError(FS(SharedFlashText::textUnknownSramBase));
}

// Read adjacent big-endian cartridge header words into a byte buffer.
static void readHeaderWords_MD(uint32_t startWord, void* destination, uint8_t byteCount) __attribute__((noinline));
static void readHeaderWords_MD(uint32_t startWord, void* destination, uint8_t byteCount) {
  uint8_t* output = (uint8_t*)destination;
  for (uint8_t offset = 0; offset < byteCount; offset += 2) {
    const word value = readWord_MD(startWord + (offset >> 1));
    output[offset] = value >> 8;
    output[offset + 1] = value & 0xFF;
  }
}

void getCartInfo_MD() {
  // Set control
  dataIn_MD();

  // Get cart size
  cartSize = ((long(readWord_MD(0xD2)) << 16) | readWord_MD(0xD3)) + 1;

  // Check for 32x compatibility
  if ((readWord_MD(0x104 / 2) == 0x2033) && (readWord_MD(0x106 / 2) == 0x3258))
    is32x = 1;
  else
    is32x = 0;

  // Get cart checksum
  chksum = readWord_MD(0xC7);

  // Get cart ID
  char id[15];
  id[14] = '\0';
  readHeaderWords_MD(0x180 / 2, id, 14);

  // Get cart name
  readHeaderWords_MD(0x150 / 2, sdBuffer, 48);
  romName[copyToRomName_MD(romName, sdBuffer, sizeof(romName) - 1)] = 0;

  // Identify games using SVP chip
  if (mdIdHasPrefix(id, PSTR("GM MK-1229 ")) || mdIdHasPrefix(id, PSTR("GM G-7001  ")))  // Virtua Racing (E/U/J)
    isSVP = 1;
  else
    isSVP = 0;

  // Fix cartridge sizes and checksums according to no-intro database
  applyMdSizeFixes();

  // Fatman (Japan)
  if (mdIdHasPrefix(id, PSTR("GM T-44013 ")) && (chksum == 0xFFFF)) {
    chksum = 0xC560;
    cartSize = 0xA0000;
  }

  // Slaughter Sport (USA)
  if (mdIdHasPrefix(romName, PSTR("GMT5604600jJ")) && (chksum == 0xFFFF)) {
    strcpy_P(romName, PSTR("SLAUGHTERSPORT"));
    chksum = 0x6BAE;
  }

  applyMdIdFixes(id);
  // Romeow & Julicat
  if (mdIdHasPrefix(romName, PSTR("ROMEOWJULICAT")) && (chksum == 0x0000)) {
    chksum = 0xB094;
    cartSize = 0x200000;
  }

  // Sonic & Knuckles checks
  SnKmode = 0;
  if (!strcmp_P(id, PSTR("GM MK-1563 -00")) && (chksum == 0xDFB3)) {
    char labelLockon[17];
    labelLockon[16] = '\0';

    // Get labelLockon
    readHeaderWords_MD(0x200100UL / 2, labelLockon, 16);

    // check Lock-on game presence
    if (!(strcmp("SEGA MEGA DRIVE ", labelLockon) & strcmp("SEGA GENESIS    ", labelLockon))) {
      char idLockon[15];
      idLockon[14] = '\0';

      // Lock-on cart checksum
      chksumLockon = readWord_MD(0x1000C7);
      // Lock-on cart size
      cartSizeLockon = ((long(readWord_MD(0x1000D2)) << 16) | readWord_MD(0x1000D3)) + 1;

      // Get IdLockon
      readHeaderWords_MD(0x200180UL / 2, idLockon, 14);

      if (mdIdHasPrefix(idLockon, PSTR("GM 00001009-0")) || mdIdHasPrefix(idLockon, PSTR("GM 00004049-0"))) { // Sonic1: the original 13-byte prefixes
        SnKmode = 2;
      } else if (!strncmp_P(idLockon, PSTR("GM 00001051-0"), 13) && idLockon[13] >= '0' && idLockon[13] <= '2') { // Sonic2 ID:GM 00001051-00 or GM 00001051-01 or GM 00001051-02
        SnKmode = 3;
        // Prepare Sonic2 Banks
        writeSSF2Map(0x509878, 1);  // 0xA130F1
      } else if (mdIdHasPrefix(idLockon, PSTR("GM MK-1079 -00"))) { // Sonic3: exact 14 bytes, idLockon[14] is NUL
        SnKmode = 4;
      } else { // Other game
        SnKmode = 5;
      }

    } else {
      SnKmode = 1;
    }
  }

  // PcConsole EEPROM Check
  for (byte i = 0; i < sizeof(eepChecksums) / sizeof(eepChecksums[0]); ++i) {
    word eepcheck = pgm_read_word(&eepChecksums[i]);
    if (eepcheck == chksum) {
      byte group = 0;
      while (i >= pgm_read_byte(&eepGroups[group].end)) ++group;
      eepdata = pgm_read_word(&eepGroups[group].settings);
      eepType = eepdata & 0x7;
      eepSize = eepdata & 0xFFF8;
      saveType = 4;  // SERIAL EEPROM
      break;
    }
  }

  // Greatest Heavyweights of the Ring (J) has blank chksum 0x0000
  // Other non-save carts might have the same blank chksum
  // Check header for PcConsole EEPROM Data
  if (chksum == 0x0000) {
    if (readWord_MD(0xD9) != 0xE840) {  // NOT SERIAL EEPROM
      eepType = 0;
      eepSize = 0;
      saveType = 0;
    }
  }

  // Codemasters EEPROM Check
  // Codemasters used the same incorrect header across multiple carts
  // Carts with checksum 0x165E or 0x168B could be EEPROM or non-EEPROM
  // Check the first DWORD in ROM (0x444E4C44) to identify the EEPROM carts
  if ((chksum == 0x165E) || (chksum == 0x168B)) {
    if (readWord_MD(0x00) != 0x444E) {  // NOT SERIAL EEPROM
      eepType = 0;
      eepSize = 0;
      saveType = 0;
    }
  }

  // CD Backup RAM Cart Check
  // 4 = 128KB (2045 Blocks) Sega CD Backup RAM Cart
  // 6 = 512KB (8189 Blocks) Ultra CD Backup RAM Cart (Aftermarket)
  word bramCheck = readWord_MD(0x00);
  const byte bramCode = byte(bramCheck);
  if ((bramCode == 4 || bramCode == 6) && bramCode == byte(chksum)) {
    bramSize = bramCode == 4 ? 0x20000UL : 0x80000UL;
  }
  if (saveType != 4) {  // NOT SERIAL EEPROM
    // Check if cart has sram
    saveType = 0;
    sramSize = 0;

    // FIXED CODE FOR SRAM/FRAM/PARALLEL EEPROM
    // 0x5241F820 SRAM (ODD BYTES/EVEN BYTES)
    // 0x5241F840 PARALLEL EEPROM - READ AS SRAM
    // 0x5241E020 SRAM (BOTH BYTES)
    if (readWord_MD(0xD8) == 0x5241) {
      word sramType = readWord_MD(0xD9);
      const bool singleByteSram = sramType == 0xF820 || sramType == 0xF840;
      if (singleByteSram || sramType == 0xE020) {
        // Get sram start and end, only for the original recognized types.
        sramBase = ((long(readWord_MD(0xDA)) << 16) | readWord_MD(0xDB));
        sramEnd = ((long(readWord_MD(0xDC)) << 16) | readWord_MD(0xDD));
      }
      if (singleByteSram) {  // SRAM/FRAM ODD/EVEN BYTES
        if (sramBase == 0x20000020 && sramEnd == 0x00010020) {  // Fix for Psy-o-blade
          sramBase = 0x200001;
          sramEnd = 0x203fff;
        }
        // Check alignment of sram
        // 0x300001 for HARDBALL '95 (U)
        // 0x3C0001 for Legend of Wukong (Aftermarket)
        if ((sramBase == 0x200001) || (sramBase == 0x300001) || (sramBase == 0x3C0001)) {
          // low byte
          saveType = 1;  // ODD

        } else if (sramBase == 0x200000) {
          // high byte
          saveType = 2;  // EVEN

        } else {
          showUnknownSramBase_MD(sramType);
        }
      } else if (sramType == 0xE020) {  // SRAM BOTH BYTES
        if (sramBase == 0x200001 || sramBase == 0x200000) {
          saveType = 3;  // BOTH
        } else if (sramBase == 0x3FFC00) {
          // Used for some aftermarket carts without sram
          saveType = 0;
        } else {
          showUnknownSramBase_MD(sramType);
        }
      }
    } else {
      // SRAM CARTS WITH BAD/MISSING HEADER SAVE DATA
      // Groups of 1, 6, 3 and 9 cartridges have identical SRAM geometry.
      static const uint16_t overrides[] PROGMEM = {
        0xC2DB,
        0xD7B6, 0xFE3E, 0xFDAD, 0x632E, 0xD2BA, 0x44FE,
        0xDB5E, 0x3428, 0x43EE,
        0xBF72, 0x72EF, 0xD723, 0x06C1, 0xDB17, 0x5B3A, 0x2CF2, 0xE9B1, 0xEEE8,
      };
      for (byte i = 0; i < sizeof(overrides) / sizeof(overrides[0]); ++i) {
        if (chksum == pgm_read_word(&overrides[i])) {
          const byte attributes = i == 0 ? 0x01 : i < 7 ? 0x04 : i < 10 ? 0x88 : 0x10;
          saveType = (attributes & 0x80) ? 3 : 1;
          sramBase = 0x200001;
          sramEnd = 0x200000UL + (uint32_t)(attributes & 0x7F) * 4096UL - 1;
          break;
        }
      }
    }
    // Normalize only recognized SRAM types, after the shared header reads.
    if (saveType == 1 || saveType == 2 || saveType == 3) {
      const unsigned long span = sramEnd - sramBase + (sramBase & 1 ? 2UL : 1UL);
      sramSize = saveType == 3 ? span : span / 2;
      sramBase >>= 1;
    }
  }

  //Get Lock-on cart name
  if (SnKmode >= 2) {
    char romNameLockon[12];

    //Change romName
    strcpy(romName, "SnK_");

    readHeaderWords_MD(0x200150UL / 2, sdBuffer, 48);
    romNameLockon[copyToRomName_MD(romNameLockon, sdBuffer, sizeof(romNameLockon) - 1)] = 0;

    char* suffix = romName + sizeof("SnK_") - 1;
    if (SnKmode >= 2 && SnKmode <= 4) {
      strcpy_P(suffix, PSTR("SONIC1"));
      suffix[sizeof("SONIC") - 1] = '1' + (SnKmode - 2);
    } else if (SnKmode == 5) {
      strcpy(suffix, romNameLockon);
    }
  }

  // Realtec Mapper Check
  word realtecCheck1 = readWord_MD(0x3F080);  // 0x7E100 "SEGA" (BootROM starts at 0x7E000)
  word realtecCheck2 = readWord_MD(0x3F081);
  if ((realtecCheck1 == 0x5345) && (realtecCheck2 == 0x4741)) {
    realtec = 1;
    strcpy(romName, "Realtec");
    cartSize = 0x80000;
  }

  // Some games are missing the ROM size in the header, in this case calculate ROM size by looking for mirror of the first line of the ROM
  // This does not work for cartridges that have SRAM mapped directly after the maskrom like Striker (Europe)
  if ((cartSize < 0x8000) || (cartSize > 0xEAF400)) {
    for (cartSize = 0x20000 / 2; cartSize < 0x400000 / 2; cartSize += 0x20000 / 2) {
      byte wordIndex = 0;
      for (; wordIndex < 9; ++wordIndex) {
        word firstWord = readWord_MD(wordIndex);
        if (firstWord != readWord_MD(cartSize + wordIndex)) break;
      }
      if (wordIndex == 9) break;
    }
    cartSize = cartSize * 2;
  }

  display_Clear();
  println_Msg(FS(SharedFlashText::textCartInfo));
  println_Msg(FS(FSTRING_SPACE));
  showRomNameLine();
  if (bramCheck != 0x00FF) {
    print_Msg(F("bramCheck: "));
    print_Msg_PaddedHex16(bramCheck);
    printBlankLine();
  }
  if (bramSize > 0) {
    print_Msg(F("bramSize(KB): "));
    println_Msg(bramSize >> 10);
  }
  print_Msg(FS(FSTRING_SIZE));
  static const char plus[] PROGMEM = "+";
  print_Msg(cartSize * 8 / 1024 / 1024);
  if (SnKmode >= 2 && SnKmode <= 5) {
    print_Msg(FS(plus));
    print_Msg(cartSizeLockon * 8 / 1024 / 1024);
    if (SnKmode == 3) {
      print_Msg(FS(plus));
      print_Msg(cartSizeSonic2 * 8 / 1024 / 1024);
    }
  }
  println_Msg(FS(SharedFlashText::textMBit));
  print_Msg(F("ChkS: "));
  print_Msg_PaddedHex16(chksum);
  if (SnKmode >= 2 && SnKmode <= 5) {
    print_Msg(FS(plus));
    print_Msg_PaddedHex16(chksumLockon);
    if (SnKmode == 3) {
      print_Msg(FS(plus));
      print_Msg_PaddedHex16(chksumSonic2);
    }
  }
  printBlankLine();
  if (saveType == 4) {
    print_Msg(F("PcConsole EEPROM: "));
    print_Msg(eepSize * 8 / 1024);
    println_Msg(FS(SharedFlashText::textKBit));
  } else {
    print_Msg(FS(SharedFlashText::textSram));
    if (sramSize > 0) {
      print_Msg(sramSize * 8 / 1024);
      println_Msg(FS(SharedFlashText::textKBit));
    } else
      println_Msg(FS(SharedFlashText::textNone));
  }
  println_Msg(FS(FSTRING_SPACE));

  // Wait for user input
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
#endif
}

void writeSSF2Map(unsigned long myAddress, word myData) {
  dataOut_MD();

  // Set TIME(PJ0) HIGH
  PORTJ |= (1 << 0);

  // 0x50987E * 2 = 0xA130FD  Bank 6 (0x300000-0x37FFFF)
  // 0x50987F * 2 = 0xA130FF  Bank 7 (0x380000-0x3FFFFF)
  PORTL = (myAddress >> 16) & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTF = myAddress & 0xFF;
  PORTC = myData;
  PORTA = (myData >> 8) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t");

  // Strobe TIME(PJ0) LOW to latch the data
  PORTJ &= ~(1 << 0);
  // Switch WR(PH5) to LOW
  PORTH &= ~(1 << 5);

  // Leave WR low for at least 200ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WR(PH5) to HIGH
  PORTH |= (1 << 5);
  // Set TIME(PJ0) HIGH
  PORTJ |= (1 << 0);

  dataIn_MD();
}

static void __attribute__((noinline)) writeSSF2PairR60_MD(word bank) {
  writeSSF2Map(0x50987E, bank);
  writeSSF2Map(0x50987F, bank + 1);
}

// Read rom and save to the SD card
// MD 16-bit reader for the benchmark-gated CRC-checked 2 Mbps PC stream.
static uint32_t md2mWordAddress = 0;
static uint8_t md2mChecksumSlot = 0;
static uint16_t md2mChecksum = 0;
static uint16_t md2mBlockSum = 0;
static bool md2mBlockPending = false;
static uint16_t md2mBlockChecksums[16];
// Only the wide PC ROM dump allocates 128 slots. Old mode and low RAM
// retain the original 16-slot array; no permanent 256-byte SRAM table.
static uint16_t* md2mWideChecksums = nullptr;
static uint16_t* md2mChecksums() {
  return md2mWideChecksums ? md2mWideChecksums : md2mBlockChecksums;
}
// Each beginBlock is followed by exactly 256 word reads. Commit the
// completed block before another begin/round or before the caller frees
// the table. This removes two global sums and slot indexing per word.
static void finishMd2mBlock() {
  if (!md2mBlockPending) return;
  uint16_t* const sums = md2mChecksums();
  const uint16_t sum = md2mWordAddress == 256UL ? 0 : md2mBlockSum;
  md2mChecksum -= sums[md2mChecksumSlot];
  md2mChecksum += sum;
  sums[md2mChecksumSlot] = sum;
  md2mBlockPending = false;
}
// Direct mode has advanced through exactly 256 words without touching
// the legacy callback's address/sum globals. Commit before another block.
void finishRetryBlock_MD(uint16_t sum) {
  md2mWordAddress += 256UL;
  md2mBlockSum = sum;
  finishMd2mBlock();
}
static void beginMd2mBlock(uint32_t byteAddress) {
  finishMd2mBlock();
  md2mChecksumSlot = (byteAddress >> 9) & (md2mWideChecksums ? 0x7F : 0x0F);
  md2mBlockSum = 0;
  md2mBlockPending = true;
  md2mWordAddress = byteAddress >> 1;
}
static void md2mRoundStarted(uint8_t round) {
  finishMd2mBlock();
  // A new window starts at round zero. Keep accepted-frame sums
  // during retries so a retransmitted frame replaces only its own sum.
  if (round == 0) memset(md2mChecksums(), 0,
                         md2mWideChecksums ? 128 * sizeof(uint16_t) : sizeof(md2mBlockChecksums));
}
static void readMd2mWord(uint8_t* output) {
  const uint32_t address = md2mWordAddress++;
  PORTF = address & 0xFF;
  PORTK = (address >> 8) & 0xFF;
  PORTL = (address >> 16) & 0xFF;
  NOP;
  PORTH &= ~(1 << 3);
  PORTH &= ~(1 << 6);
  PORTJ &= ~(1 << 1);
  PORTG &= ~(1 << 5);
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  output[0] = PINA;
  output[1] = PINC;
  PORTH |= (1 << 3);
  PORTH |= (1 << 6);
  PORTJ |= (1 << 1);
  PORTG |= (1 << 5);
  // The first/header block is excluded at finishMd2mBlock(), not in
  // the hot word loop. Preserve the original big-endian sum modulo 65536.
  md2mBlockSum += ((uint16_t)output[0] << 8) | output[1];
}

// Read a 256-word block for ordinary standalone MD ROMs.
// Keep the cartridge control-signal order and access NOPs unchanged.
static inline __attribute__((always_inline)) void readMdSdLatchedPair_MD(byte* buffer) {
  NOP;
  PORTH &= ~(1 << 3);
  PORTH &= ~(1 << 6);
  PORTJ &= ~(1 << 1);
  PORTG &= ~(1 << 5);

  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;

  *buffer++ = PINA;
  *buffer++ = PINC;

  PORTH |= (1 << 3);
  PORTH |= (1 << 6);
  PORTJ |= (1 << 1);
  PORTG |= (1 << 5);
}
static inline __attribute__((always_inline)) void readMdSdPair_MD(uint32_t address, byte* buffer) {
  PORTF = address & 0xFF;
  PORTK = (address >> 8) & 0xFF;
  PORTL = (address >> 16) & 0xFF;
  readMdSdLatchedPair_MD(buffer);
}
static uint16_t __attribute__((noinline)) readMdSdBlock_MD(uint32_t address, uint16_t checksum, byte* buffer) {
#if OPTION_SD_FASTCRC_PHASE33
  // Both callers use 256-word-aligned blocks of ordinary MD ROMs.
  // Keep a guarded legacy path for any future unaligned caller.
  if (!(address & 255UL)) {
    PORTK = uint8_t(address >> 8);
    PORTL = uint8_t(address >> 16);
    uint8_t low = 0;
    do {
      PORTF = low;
      readMdSdLatchedPair_MD(buffer);
      checksum += (uint16_t(buffer[0]) << 8) | buffer[1];
      buffer += 2;
    } while (++low);
    return checksum;
  }
#endif
  for (uint16_t wordIndex = 0; wordIndex < 256; ++wordIndex, ++address, buffer += 2) {
    readMdSdPair_MD(address, buffer);
    checksum += ((uint16_t)buffer[0] << 8) | (uint16_t)buffer[1];
  }
  return checksum;
}
#if SD_OTHER_PREFETCH_ENABLED
#if OPTION_MD_SD_AVR
#if OPTION_SD_FASTCRC_TIGHT && OPTION_MD_SD_RAM_CRC
// Scoped RAM CRC32 table for a synchronous physical ROM dump. The separate
// 512-byte prefetch buffer may borrow idle PC payload; the table never does.
static uint32_t* mdSdRamCrcTable;
#endif
static void sendRomSector_MD(const uint8_t* src, uint8_t* dst, uint32_t address,
                             SdFastCrcCandidate& candidate) {
  // The driver only accepts aligned 512-byte offsets; word addresses
  // therefore fit exactly within one 256-word PORTF sweep.
  const uint32_t wordAddress = address >> 1;
  PORTK = uint8_t(wordAddress >> 8);
  PORTL = uint8_t(wordAddress >> 16);
#if OPTION_SD_FASTCRC_TIGHT && OPTION_MD_SD_RAM_CRC
  if (mdSdRamCrcTable) {
    candidate.raw = mdSdFastCrcRamSend512(src, dst, uint16_t(wordAddress),
        candidate.raw, mdSdRamCrcTable, &candidate.sum);
    return;
  }
#endif
  candidate.raw = mdSdFastCrcSend512(src, dst, uint16_t(wordAddress),
      candidate.raw, PcLink::crc32FlashTable(), &candidate.sum);
}
#else
static void readRomPair_MD(uint32_t address, uint8_t* buffer) {
  readMdSdPair_MD(address >> 1, buffer);
}
#endif
#endif

static void showChecksumMismatch_MD(uint16_t checksum, bool newline) __attribute__((noinline));
static void showChecksumMismatch_MD(uint16_t checksum, bool newline) {
  if (newline) {
    println_Msg(FS(SharedFlashText::textError));
  } else {
    print_Msg(FS(SharedFlashText::textError));
  }
  char calcsumStr[5];
  formatFixedHex(calcsumStr, checksum, 4);
  println_Msg(calcsumStr);
  print_Error(FS(FSTRING_EMPTY));
  display_Update();
}

static void __attribute__((noinline)) reportMdChecksum(uint16_t expected, uint16_t actual, bool newline) {
  if (expected == actual) showOkAndUpdate();
  else showChecksumMismatch_MD(actual, newline);
}

static word advanceLockonBufferR39_MD(word d) __attribute__((noinline));
static word advanceLockonBufferR39_MD(word d) {
  d += 2;
  if (d == 512) {
    writeSdBufferBlock();
    d = 0;
  }
  return d;
}

static void readMdBufferBlockR83_MD(unsigned long addressBase, uint16_t* checksum, bool skipHeader, bool toggleClock) __attribute__((noinline));
static void readMdBufferBlockR83_MD(unsigned long addressBase, uint16_t* checksum, bool skipHeader, bool toggleClock) {
  word d = 0;
  for (int currWord = 0; currWord < 512; currWord++) {
    unsigned long myAddress = addressBase + currWord;
    PORTF = myAddress & 0xFF;
    PORTK = (myAddress >> 8) & 0xFF;
    PORTL = (myAddress >> 16) & 0xFF;
    NOP;
    PORTH &= ~(1 << 3);
    PORTH &= ~(1 << 6);
    PORTJ &= ~(1 << 1);
    PORTG &= ~(1 << 5);
    if (isSVP) {
      if (toggleClock) PORTH ^= (1 << 1);
      else pulse_clock(10);
    }
    NOP; NOP; NOP; NOP; NOP; NOP;
    sdBuffer[d] = PINA;
    sdBuffer[d + 1] = PINC;
    PORTH |= (1 << 3);
    PORTH |= (1 << 6);
    PORTJ |= (1 << 1);
    PORTG |= (1 << 5);
    if (isSVP) {
      if (toggleClock) PORTH ^= (1 << 1);
      else pulse_clock(10);
    }
    if (!skipHeader || currWord >= 256) {
      *checksum += ((sdBuffer[d] << 8) | sdBuffer[d + 1]);
    }
    d = advanceLockonBufferR39_MD(d);
  }
}

#if OPTION_SD_OTHER_FASTCRC
void readROM_MD(SdRomFastStream& stream) {
#else
void readROM_MD() {
#endif
  // Checksum
  uint16_t calcCKS = 0;
  uint16_t calcCKSLockon = 0;
  uint16_t calcCKSSonic2 = 0;

  // Set control
  dataIn_MD();

  // Get name, add extension and convert to char array for sd lib
  createFolderAndOpenFile("MD", "ROM", romName, "BIN");

  // Phantasy Star/Beyond Oasis with 74HC74 and 74HC139 switch ROM/SRAM at address 0x200000
  if (0x200000 < cartSize && cartSize < 0x400000) {
    enableSram_MD(0);
  }

  // Prepare SSF2 Banks
  if (cartSize > 0x400000) {
    writeSSF2PairR60_MD(6);
  }
  byte offsetSSF2Bank = 0;

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = (uint32_t)(cartSize);
  if (SnKmode >= 2) totalProgressBar += (uint32_t)cartSizeLockon;
  if (SnKmode == 3) totalProgressBar += (uint32_t)cartSizeSonic2;
  startProgressBar(totalProgressBar);

  bool md2mTransferred = false;

  // Only ordinary MD ROMs use the CRC-checked 2 Mbps retry stream.
  // Mapper/clock-sensitive cartridges retain the original reader path.
  const bool md2mEligible = PcLink::usingPcStorage() && myFile.isPc()
                            && !is32x && !isSVP && SnKmode == 0
                            && cartSize <= 0x400000;
  if (md2mEligible) {
    md2mChecksum = 0;
    md2mBlockPending = false;
    // Only offer 64 KiB with enough RAM for independent retry checksums.
    if (PcLink::sampleRam(PcLink::RAM_TRANSFER) >= 2048) {
      md2mWideChecksums = static_cast<uint16_t*>(malloc(128 * sizeof(uint16_t)));
      if (md2mWideChecksums && PcLink::sampleRam(PcLink::RAM_TRANSFER) < 1536) {
        free(md2mWideChecksums);
        md2mWideChecksums = nullptr;
      }
    }
    md2mRoundStarted(0);
    md2mTransferred = myFile.romRetry2M(cartSize, beginMd2mBlock, readMd2mWord,
                                        md2mWideChecksums ? PcLink::RETRY_PROFILE_MD_WIDE : PcLink::RETRY_PROFILE_MD,
                                        md2mRoundStarted);
    finishMd2mBlock();
    free(md2mWideChecksums);
    md2mWideChecksums = nullptr;
    if (md2mTransferred) calcCKS = md2mChecksum;
  }

  const bool useMdStandaloneFastPath = !PcLink::usingPcStorage() && !myFile.isPc()
                                      && !is32x && !isSVP && SnKmode == 0
                                      && cartSize <= 0x400000;

#if OPTION_SD_ROM_WRITE_FAST || OPTION_SD_OTHER_FASTCRC
  SdRomWriteScope scope;
  if (!md2mTransferred && useMdStandaloneFastPath && !(cartSize & 1023UL)) {
#if OPTION_SD_OTHER_FASTCRC
    beginSdFastStream(stream, cartSize);
#endif
#if OPTION_SD_ROM_WRITE_FAST
    beginSdRomWrite(scope, cartSize);
#endif
  }
#endif
  if (!md2mTransferred && useMdStandaloneFastPath) {
#if SD_OTHER_PREFETCH_ENABLED
    SdRomPairPipeline pipeline;
    beginSdOtherPrefetch(pipeline, stream, scope,
        OPTION_MD_SD_AVR && OPTION_SD_FASTCRC_TIGHT && OPTION_MD_SD_RAM_CRC &&
        OPTION_MD_SD_BORROW_PC_BUFFER);
#if OPTION_MD_SD_AVR && OPTION_SD_FASTCRC_TIGHT && OPTION_MD_SD_RAM_CRC
    if (pipeline.extra) {
      // Preserve the same 1280-byte reserve whether the prefetch sector
      // was borrowed or allocated. Never lower the threshold for speed.
      if (PcLink::sampleRam(PcLink::RAM_TRANSFER) >= 2306) {
        mdSdRamCrcTable = PcLink::acquireSdCrc32RamTable();
        if (mdSdRamCrcTable && PcLink::sampleRam(PcLink::RAM_TRANSFER) < 1280) {
          free(mdSdRamCrcTable);
          mdSdRamCrcTable = nullptr;
        }
      }
      // No benefit if the RAM table could not be allocated. Return any
      // loan and retry the existing heap-backed Flash path instead.
      if (!mdSdRamCrcTable && PcLink::releaseSdPrefetchBuffer(pipeline.extra)) {
        pipeline.extra = nullptr;
        beginSdOtherPrefetch(pipeline, stream, scope);
      }
      sdHostCrcTable(mdSdRamCrcTable != nullptr);
    }
#endif
    if (pipeline.extra) {
      pipeline.resetBank(sdBuffer);
      // Eligible stream is nonzero, sector-aligned, and at most 4 MiB.
      uint16_t blocksLeft = uint16_t(cartSize >> 9);
      uint32_t nextAddress = 512;
      do {
        if ((nextAddress & 32767UL) == 512) blinkLED();
        if (!pipeline.ready) readMdSdBlock_MD((nextAddress - 512UL) >> 1, 0, pipeline.data);
        writeSdOtherPrefetch(pipeline, stream, scope, nextAddress,
            blocksLeft > 1,
#if OPTION_MD_SD_AVR
            nullptr, SD_PAIR_BE16, sendRomSector_MD);
#else
            readRomPair_MD, SD_PAIR_BE16);
#endif
        if (!(nextAddress & 1023UL))
          drawSdRomProgress(nextAddress, totalProgressBar);
        nextAddress += 512UL;
      } while (--blocksLeft);
#if OPTION_MD_SD_AVR && OPTION_SD_FASTCRC_TIGHT && OPTION_MD_SD_RAM_CRC
      free(mdSdRamCrcTable);
      mdSdRamCrcTable = nullptr;
#endif
      calcCKS = stream.sum;
    } else
#endif
    {
    // Allocate the 1 KiB batching buffer only for this MD standalone SD dump.
    // If allocation fails, retain the original 512-byte writes using sdBuffer.
    byte* mdBatchBuffer = (byte*)malloc(1024);
    if (!mdBatchBuffer) {
      println_Msg(F("[MD SD] 1 KiB batch buffer allocation failed; using 512-byte writes"));
    }

    for (unsigned long currBuffer = 0; currBuffer < cartSize / 2; currBuffer += 512) {
      if (currBuffer % 16384 == 0) blinkLED();

      for (uint8_t half = 0; half < 2; ++half) {
        const uint32_t blockAddress = currBuffer + ((uint32_t)half * 256UL);
        byte* blockBuffer = mdBatchBuffer ? mdBatchBuffer + ((uint16_t)half * 512U) : sdBuffer;
        const uint16_t nextChecksum = readMdSdBlock_MD(blockAddress, calcCKS, blockBuffer);
        // Preserve the legacy rule: omit the first 256 header words.
        if (currBuffer != 0 || half != 0) calcCKS = nextChecksum;

        if (!mdBatchBuffer) {
#if OPTION_SD_OTHER_FASTCRC
          writeSdFastStream(stream, scope, sdBuffer, 512, false);
#else
          writeSdBufferBlock();
#endif
        }
      }

      if (mdBatchBuffer) {
#if OPTION_SD_OTHER_FASTCRC
        writeSdFastStream(stream, scope, mdBatchBuffer, 1024, false);
#else
        myFile.write(mdBatchBuffer, 1024);
#endif
      }

      processedProgressBar += 1024;
      drawSdRomProgress(processedProgressBar, totalProgressBar);
    }

    free(mdBatchBuffer);
    }
#if SD_OTHER_PREFETCH_ENABLED
    finishSdOtherPrefetch(pipeline, stream);
#endif
  } else if (!md2mTransferred) {

  for (unsigned long currBuffer = 0; currBuffer < cartSize / 2; currBuffer += 512) {
    // Blink led
    if (currBuffer % 16384 == 0)
      blinkLED();

    // SSF2 and Demons of Asteborg bank switches occur at eleven aligned boundaries.
    if (currBuffer >= 0x200000UL && currBuffer <= 0x700000UL &&
        (currBuffer & 0x7FFFFUL) == 0) {
      const byte bank = currBuffer >> 19;
      writeSSF2PairR60_MD(bank * 2);
      offsetSSF2Bank = bank - 3;
    }


    readMdBufferBlockR83_MD(currBuffer - ((unsigned long)offsetSSF2Bank * 0x80000UL), &calcCKS, currBuffer == 0, false);

    // update progress bar
    processedProgressBar += 1024;
    drawSdRomProgress(processedProgressBar, totalProgressBar);
  }
  if (SnKmode >= 2) {
    for (unsigned long currBuffer = 0; currBuffer < cartSizeLockon / 2; currBuffer += 512) {
      // Blink led
      if (currBuffer % 16384 == 0)
        blinkLED();


      readMdBufferBlockR83_MD(currBuffer + cartSize / 2, &calcCKSLockon, currBuffer == 0, false);

      // update progress bar
      processedProgressBar += 1024;
      drawSdRomProgress(processedProgressBar, totalProgressBar);
    }
  }
  if (SnKmode == 3) {
    for (unsigned long currBuffer = 0; currBuffer < cartSizeSonic2 / 2; currBuffer += 512) {
      // Blink led
      if (currBuffer % 16384 == 0)
        blinkLED();


      readMdBufferBlockR83_MD(currBuffer + (cartSize + cartSizeLockon) / 2, &calcCKSSonic2, false, true);

      // update progress bar
      processedProgressBar += 1024;
      drawSdRomProgress(processedProgressBar, totalProgressBar);
    }
  }
  } // End of the original reader path when the MD 2 Mbps profile is unavailable.
  if (md2mTransferred) {
    processedProgressBar = totalProgressBar;
    drawSdRomProgress(processedProgressBar, totalProgressBar);
  }

#if OPTION_SD_OTHER_FASTCRC
  finishSdFastStream(stream, scope);
#elif OPTION_SD_ROM_WRITE_FAST
  finishSdRomWrite(scope);
#else
  closeCurrentFile();
#endif
  // Reset SSF2 Banks
  if (cartSize > 0x400000) {
    writeSSF2PairR60_MD(6);
  }

  // Calculate internal checksum
  print_Msg(F("Internal checksum..."));
  display_Update();
  reportMdChecksum(chksum, calcCKS, true);

  // More checksums
  if (SnKmode >= 2) {
    print_Msg(F("Lock-on checksum..."));
    reportMdChecksum(chksumLockon, calcCKSLockon, false);
  }
  if (SnKmode == 3) {
    print_Msg(F("Adittional checksum..."));
    reportMdChecksum(chksumSonic2, calcCKSSonic2, false);
  }
}

/******************************************
  SRAM functions
*****************************************/
// Sonic 3 sram enable
void enableSram_MD(boolean enableSram) {
  dataOut_MD();

  // Set D0 to either 1(enable SRAM) or 0(enable ROM)
  PORTC = enableSram;

  // Strobe TIME(PJ0) LOW to latch the data
  PORTJ &= ~(1 << 0);
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
  // Set TIME(PJ0) HIGH
  PORTJ |= (1 << 0);
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  dataIn_MD();
}

// Write sram to cartridge
void writeSram_MD() {
  dataOut_MD();

  // Create filepath
  appendPathAndShowWritingProgress();

  // Open file on sd card
  if (openSelectedFileForRead()) {
    if (saveType == 1 || saveType == 2 || saveType == 3) {
      for (unsigned long currByte = sramBase; currByte < sramBase + sramSize; currByte++) {
        word data = 0;
        // Consume the high byte first, including optional padding.
        if (saveType != 1)
          data = word(byte(myFile.read())) << 8;
        else if (segaSram16bit > 0)
          myFile.read();
        if (saveType != 2)
          data |= byte(myFile.read());
        else if (segaSram16bit > 0)
          myFile.read();
        writeWord_MD(currByte, data);
      }
    } else {
      print_Error(FS(SharedFlashText::textUnknownSaveType));
    }

    // Close the file:
    closeAndShowDone();
  } else {
    fatalSdError();
  }
  dataIn_MD();
}

// Read sram and save to the SD card
static void readSramBuffer_MD(unsigned long currBuffer, bool verifying) __attribute__((noinline));
static void readSramBuffer_MD(unsigned long currBuffer, bool verifying) {
  for (int currWord = 0; currWord < 256; currWord++) {
    word myWord = readWord_MD(currBuffer + currWord);
    if (saveType == 3) {
      sdBuffer[currWord * 2] = (myWord >> 8) & 0xFF;
      sdBuffer[currWord * 2 + 1] = myWord & 0xFF;
    } else if (saveType == 1 || saveType == 2) {
      byte value = saveType == 2 ? (myWord >> 8) & 0xFF : myWord & 0xFF;
      if (verifying || segaSram16bit > 0) {
        sdBuffer[currWord * 2] = value;
        if (!verifying)
          sdBuffer[currWord * 2 + 1] = value;
      } else {
        sdBuffer[currWord] = value;
      }
    }
  }
}

void readSram_MD() {
  dataIn_MD();

  // Get name, add extension and convert to char array for sd lib
  createFolder("MD", "SAVE", romName, "srm");

  // write new folder number back to eeprom
  foldern = foldern + 1;
  EEPROM_writeAnything(0, foldern);

  // Open file on sd card
  if (!openNamedOutputFile()) {
    fatalSdError();
  }

  for (unsigned long currBuffer = sramBase; currBuffer < sramBase + sramSize; currBuffer += 256) {
    readSramBuffer_MD(currBuffer, false);
    if (saveType == 3 || segaSram16bit > 0)
      writeSdBufferBlock();
    else
      myFile.write(sdBuffer, 256);
  }
  if (segaSram16bit == 2) {
    // pad to 64KB
    for (int i = 0; i < 512; i++) {
      sdBuffer[i] = 0xFF;
    }
    unsigned long padsize = (1UL << 16) - (sramSize << 1);
    unsigned long padblockcount = padsize >> 9;  // number of 512 byte blocks
    for (unsigned long i = 0; i < padblockcount; i++) {
      writeSdBufferBlock();
    }
  }
  // Close the file:
  closeAndShowSaveFolder();
}

unsigned long verifySram_MD() {
  dataIn_MD();
  writeErrors = 0;

  // Open file on sd card
  if (openSelectedFileForRead()) {
    for (unsigned long currBuffer = sramBase; currBuffer < sramBase + sramSize; currBuffer += 256) {
      readSramBuffer_MD(currBuffer, true);
      int step = saveType == 3 ? 1 : 2;
      // Check sdBuffer content against file on sd card
      for (int i = 0; i < 512; i += step) {
        if (saveType == 1 && segaSram16bit > 0) {
          // skip high byte
          myFile.read();
        }
        byte b = myFile.read();
        if (saveType == 2 && segaSram16bit > 0) {
          // skip low byte
          myFile.read();
        }
        if (b != sdBuffer[i]) {
          writeErrors++;
        }
      }
    }

    // Close the file:
    closeCurrentFile();
  } else {
    fatalSdError();
  }
  // Return 0 if verified ok, or number of errors
  return writeErrors;
}

#ifdef ENABLE_FLASH
//******************************************
// Flashrom Functions
//******************************************
void resetFlash_MD() {
  // Set data pins to output
  dataOut_MD();

  // Reset command sequence
  writeFlash_MD(0x5555, 0xaa);
  writeFlash_MD(0x2aaa, 0x55);
  writeFlash_MD(0x5555, 0xf0);

  // Set data pins to input again
  dataIn_MD();
}

void write29F1610_MD() {
  // Create filepath
  appendSelectedFilePath();
  showFlashingFileAndUpdate();

  // Open file on sd card
  if (openSelectedFileForRead()) {
    // Get rom size from file
    fileSize = myFile.fileSize();
    if (fileSize > flashSize) {
      print_FatalError(file_too_big_STR);
    }
    // Set data pins to output
    dataOut_MD();

    //Initialize progress bar
    uint32_t processedProgressBar = 0;
    uint32_t totalProgressBar = (uint32_t)fileSize / 2;
    startProgressBar(totalProgressBar);

    // Fill sdBuffer with 1 page at a time then write it repeat until all bytes are written
    int d = 0;
    for (unsigned long currByte = 0; currByte < fileSize / 2; currByte += 64) {
      readSdBuffer128();

      // Blink led
      if (currByte % 4096 == 0) {
        blinkLED();
      }

      // Write command sequence
      writeFlash_MD(0x5555, 0xaa);
      writeFlash_MD(0x2aaa, 0x55);
      writeFlash_MD(0x5555, 0xa0);

      // Write one full page at a time
      for (byte c = 0; c < 64; c++) {
        word currWord = ((sdBuffer[d] & 0xFF) << 8) | (sdBuffer[d + 1] & 0xFF);
        writeFlash_MD(currByte + c, currWord);
        d += 2;
      }
      d = 0;

      // Check if write is complete
      delayMicroseconds(100);
      busyCheck_MD();

      // update progress bar
      processedProgressBar += 64;
      draw_progressbar(processedProgressBar, totalProgressBar);
    }

    // Set data pins to input again
    dataIn_MD();

    // Close the file:
    closeCurrentFile();
  } else {
    showOpenFileErrorAndUpdate();
  }
}

void write29GL_MD() {
  // Create filepath
  appendSelectedFilePath();
  showFlashingFileAndUpdate();

  // Open file on sd card
  if (openSelectedFileForRead()) {
    // Get rom size from file
    fileSize = myFile.fileSize();
    if (fileSize > flashSize) {
      print_FatalError(file_too_big_STR);
    }
    // Set data pins to output
    dataOut_MD();

    //Initialize progress bar
    uint32_t processedProgressBar = 0;
    uint32_t totalProgressBar = (uint32_t)fileSize;
    startProgressBar(totalProgressBar);

    for (unsigned long currSdBuffer = 0; currSdBuffer < fileSize; currSdBuffer += 512) {
      readSdBufferBlock();

      // Blink led
      if (currSdBuffer % 4096 == 0) {
        blinkLED();
      }

      for (int currWriteBuffer = 0; currWriteBuffer < 512; currWriteBuffer += 32) {
        // Two unlock cycles
        writeFlash_MD(0x555, 0xaa);
        writeFlash_MD(0x2aa, 0x55);
        // Write Buffer Load command to Sector Address
        writeFlash_MD((currSdBuffer + currWriteBuffer) / 2, 0x25);
        // Sector Address, Word count
        writeFlash_MD((currSdBuffer + currWriteBuffer) / 2, 16 - 1);

        // Load buffer
        word currWord;
        for (byte currByte = 0; currByte < 32; currByte += 2) {
          currWord = ((sdBuffer[currWriteBuffer + currByte] & 0xFF) << 8) | (sdBuffer[currWriteBuffer + currByte + 1] & 0xFF);
          writeFlash_MD((currSdBuffer + currWriteBuffer + currByte) / 2, currWord);
        }

        // Write buffer
        writeFlash_MD((currSdBuffer + currWriteBuffer + 32 - 2) / 2, 0x29);

        // Check if write is complete
        // Set data pins to input
        dataIn_MD();

        // Read the status register
        word statusReg = readFlash_MD((currSdBuffer + currWriteBuffer + 32 - 2) / 2);

        while ((statusReg | 0xFF7F) != (currWord | 0xFF7F)) {
          statusReg = readFlash_MD((currSdBuffer + currWriteBuffer + 32 - 2) / 2);
        }

        // Set data pins to output
        dataOut_MD();
      }
      // update progress bar
      processedProgressBar += 512;
      draw_progressbar(processedProgressBar, totalProgressBar);
    }

    // Set data pins to input again
    dataIn_MD();

    // Close the file:
    closeCurrentFile();
  } else {
    showOpenFileErrorAndUpdate();
  }
}

void idFlash_MD() {
  // Set data pins to output
  dataOut_MD();

  // ID command sequence
  writeFlash_MD(0x5555, 0xaa);
  writeFlash_MD(0x2aaa, 0x55);
  writeFlash_MD(0x5555, 0x90);

  // Set data pins to input again
  dataIn_MD();

  // Read the two id bytes into a string
  flashid = (readFlash_MD(0) & 0xFF) << 8;
  flashid |= readFlash_MD(1) & 0xFF;
  formatFlashId();
}

byte readStatusReg_MD() {
  // Set data pins to output
  dataOut_MD();

  // Status reg command sequence
  writeFlash_MD(0x5555, 0xaa);
  writeFlash_MD(0x2aaa, 0x55);
  writeFlash_MD(0x5555, 0x70);

  // Set data pins to input again
  dataIn_MD();

  // Read the status register
  byte statusReg = readFlash_MD(0);
  return statusReg;
}

void eraseFlash_MD() {
  // Set data pins to output
  dataOut_MD();

  // Erase command sequence
  writeFlash_MD(0x5555, 0xaa);
  writeFlash_MD(0x2aaa, 0x55);
  writeFlash_MD(0x5555, 0x80);
  writeFlash_MD(0x5555, 0xaa);
  writeFlash_MD(0x2aaa, 0x55);
  writeFlash_MD(0x5555, 0x10);

  // Set data pins to input again
  dataIn_MD();

  busyCheck_MD();
}

void blankcheck_MD() {
  blank = 1;
  for (unsigned long currByte = 0; currByte < flashSize / 2; currByte++) {
    if (readFlash_MD(currByte) != 0xFFFF) {
      currByte = flashSize / 2;
      blank = 0;
    }
    if (currByte % 4096 == 0) {
      blinkLED();
    }
  }
  if (!blank) {
    print_Error(FS(SharedFlashText::textErrorNotBlank));
  }
}

void verifyFlash_MD() {
  // Open file on sd card
  if (openSelectedFileForRead()) {
    // Get rom size from file
    fileSize = myFile.fileSize();
    if (fileSize > flashSize) {
      print_FatalError(file_too_big_STR);
    }

    blank = 0;
    word d = 0;
    for (unsigned long currByte = 0; currByte < fileSize / 2; currByte += 256) {
      if (currByte % 4096 == 0) {
        blinkLED();
      }
      //fill sdBuffer
      readSdBufferBlock();
      for (int c = 0; c < 256; c++) {
        word currWord = ((sdBuffer[d] << 8) | sdBuffer[d + 1]);

        if (readFlash_MD(currByte + c) != currWord) {
          blank++;
        }
        d += 2;
      }
      d = 0;
    }
    if (blank == 0) {
      println_Msg(FS(SharedFlashText::textFlashromVerifiedOK));
      display_Update();
    } else {
      showVerificationErrorCount(blank);
    }
    // Close the file:
    closeCurrentFile();
  } else {
    showOpenFileErrorAndUpdate();
  }
}

// Delay between write operations based on status register
void busyCheck_MD() {
  // Set data pins to input
  dataIn_MD();

  // Read the status register
  word statusReg = readFlash_MD(0);

  while ((statusReg | 0xFF7F) != 0xFFFF) {
    statusReg = readFlash_MD(0);
  }

  // Set data pins to output
  dataOut_MD();
}
#endif

//******************************************
// EEPROM Functions
//******************************************
void EepromInit(byte eepmode) {    // Acclaim Type 2
  PORTF = 0x00;                    // ADDR A0-A7
  PORTK = 0x00;                    // ADDR A8-A15
  PORTL = 0x10;                    // ADDR A16-A23
  PORTA = 0x00;                    // DATA D8-D15
  PORTH |= (1 << 0);               // /RES HIGH
  PORTC = eepmode;                 // EEPROM Switch:  0 = Enable (Read EEPROM), 1 = Disable (Read ROM)
  PORTH &= ~(1 << 3);              // CE LOW
  PORTH &= ~(1 << 4) & ~(1 << 5);  // /UDSW + /LDSW LOW
  PORTH |= (1 << 6);               // OE HIGH
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
  PORTH |= (1 << 4) | (1 << 5);  // /UDSW + /LDSW HIGH
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

static void writeWord_Acclaim_MD(unsigned long myAddress, word myData, byte activeSwitch, byte inactiveSwitch) __attribute__((noinline));
static void writeWord_Acclaim_MD(unsigned long myAddress, word myData, byte activeSwitch, byte inactiveSwitch) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;
  PORTC = myData;
  PORTH &= ~(1 << 3);  // CE LOW
  PORTH &= ~activeSwitch;
  PORTH |= inactiveSwitch;
  PORTH |= (1 << 6);   // OE HIGH
  if (eepSize > 0x100)
    __asm__("nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");
  else
    delayMicroseconds(100);
  PORTH |= activeSwitch;
  if (eepSize > 0x100)
    __asm__("nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t");
  else
    delayMicroseconds(100);
}

void writeWord_SDA(unsigned long myAddress, word myData) {
  writeWord_Acclaim_MD(myAddress, myData, (1 << 5), (1 << 4));
}

void writeWord_SCL(unsigned long myAddress, word myData) {
  writeWord_Acclaim_MD(myAddress, myData, (1 << 4), (1 << 5));
}

void writeWord_CM(unsigned long myAddress, word myData) {  // Codemasters
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;
  PORTC = myData;
  PORTA = (myData >> 8) & 0xFF;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t");

  // Switch WR(PH4) to LOW
  PORTH &= ~(1 << 4);
  // Setting CS(PH3) LOW
  PORTH &= ~(1 << 3);
  // Pulse CLK(PH1)
  PORTH ^= (1 << 1);

  // Leave WR low for at least 200ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Pulse CLK(PH1)
  PORTH ^= (1 << 1);
  // Setting CS(PH3) HIGH
  PORTH |= (1 << 3);
  // Switch WR(PH4) to HIGH
  PORTH |= (1 << 4);

  // Leave WR high for at least 50ns
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

// EEPROM COMMANDS
void EepromStart() {
  if (eepType == 2) {               // Acclaim Type 2
    writeWord_SDA(0x100000, 0x00);  // sda low
    writeWord_SCL(0x100000, 0x00);  // scl low
    writeWord_SDA(0x100000, 0x01);  // sda high
    writeWord_SCL(0x100000, 0x01);  // scl high
    writeWord_SDA(0x100000, 0x00);  // sda low
    writeWord_SCL(0x100000, 0x00);  // scl low
  } else if (eepType == 5) {        // Codemasters
    writeWord_CM(0x180000, 0x00);   // sda low, scl low
    writeWord_CM(0x180000, 0x02);   // sda low, scl high
    writeWord_CM(0x180000, 0x03);   // sda, scl high
    writeWord_CM(0x180000, 0x02);   // sda low, scl high
    writeWord_CM(0x180000, 0x00);   // START
  } else {
    const byte highValue = eepType == 4 ? 0xC0 : 0x03;
    const byte lowValue = eepType == 4 ? 0x40 : 0x02;
    writeWord_MD(0x100000, 0x00);  // sda low, scl low
    writeWord_MD(0x100000, highValue);
    writeWord_MD(0x100000, lowValue);
    writeWord_MD(0x100000, 0x00);  // START
  }
}

static void setEepromBit_MD(byte bitValue) __attribute__((noinline));
static void setEepromBit_MD(byte bitValue) {
  if (eepType == 2) {
    writeWord_SDA(0x100000, bitValue);
    writeWord_SCL(0x100000, 0x01);
    writeWord_SDA(0x100000, bitValue);
    writeWord_SCL(0x100000, 0x00);
  } else if (eepType == 4) {
    byte value = bitValue ? 0x80 : 0x00;
    writeWord_MD(0x100000, value);
    writeWord_MD(0x100000, value | 0x40);
    writeWord_MD(0x100000, value);
    if (bitValue)
      writeWord_MD(0x100000, 0x00);
  } else if (eepType == 5) {
    writeWord_CM(0x180000, bitValue);
    writeWord_CM(0x180000, bitValue | 0x02);
    writeWord_CM(0x180000, bitValue);
    if (bitValue)
      writeWord_CM(0x180000, 0x00);
  } else {
    writeWord_MD(0x100000, bitValue);
    writeWord_MD(0x100000, bitValue | 0x02);
    writeWord_MD(0x100000, bitValue);
    if (bitValue)
      writeWord_MD(0x100000, 0x00);
  }
}

void EepromSet0() {
  setEepromBit_MD(0);
}

void EepromSet1() {
  setEepromBit_MD(1);
}

void EepromDevice() {  // 24C02+
  EepromSet1();
  EepromSet0();
  EepromSet1();
  EepromSet0();
}

void EepromSetDeviceAddress(word addrhi) {  // 24C02+
  for (int i = 0; i < 3; i++) {
    if ((addrhi >> 2) & 0x1)  // Bit is HIGH
      EepromSet1();
    else  // Bit is LOW
      EepromSet0();
    addrhi <<= 1;  // rotate to the next bit
  }
}

void EepromStatus() {  // ACK
  byte eepStatus = 1;
  if (eepType == 1 || eepType == 3) {
    const byte ackMask = eepType == 1 ? 0x02 : 0x01;
    writeWord_MD(0x100000, 0x01);  // sda high, scl low
    writeWord_MD(0x100000, 0x03);  // sda high, scl high
    do {
      dataIn_MD();
      eepStatus = (readWord_MD(0x100000) & ackMask) != 0;
      dataOut_MD();
      delayMicroseconds(4);
    } while (eepStatus == 1);
    writeWord_MD(0x100000, 0x01);  // sda high, scl low
  } else if (eepType == 2) {        // Acclaim Type 2
    writeWord_SDA(0x100000, 0x01);  // sda high
    writeWord_SCL(0x100000, 0x01);  // scl high
    do {
      dataIn_MD();
      eepStatus = (readWord_MD(0x100000) & 0x1);
      dataOut_MD();
      delayMicroseconds(4);
    } while (eepStatus == 1);
    writeWord_SCL(0x100000, 0x00);  // scl low
  } else if (eepType == 4) {       // EA
    writeWord_MD(0x100000, 0x80);  // sda high, scl low
    writeWord_MD(0x100000, 0xC0);  // sda high, scl high
    do {
      dataIn_MD();
      eepStatus = ((readWord_MD(0x100000) >> 7) & 0x1);
      dataOut_MD();
      delayMicroseconds(4);
    } while (eepStatus == 1);
    writeWord_MD(0x100000, 0x80);  // sda high, scl low
  } else if (eepType == 5) {       // Codemasters
    writeWord_CM(0x180000, 0x01);  // sda high, scl low
    writeWord_CM(0x180000, 0x03);  // sda high, scl high
    do {
      dataIn_MD();
      eepStatus = ((readWord_MD(0x1C0000) >> 7) & 0x1);
      dataOut_MD();
      delayMicroseconds(4);
    } while (eepStatus == 1);
    writeWord_CM(0x180000, 0x01);  // sda high, scl low
  }
}

void EepromReadMode() {
  EepromSet1();    // READ
  EepromStatus();  // ACK
}

void EepromWriteMode() {
  EepromSet0();    // WRITE
  EepromStatus();  // ACK
}

void EepromReadData() {
  if (eepType == 1 || eepType == 3 || eepType == 4) {
    const byte bitShift = eepType == 4 ? 7 : (eepType == 1 ? 1 : 0);
    const byte clockHigh = eepType == 4 ? 0xC0 : 0x03;
    const byte clockLow = eepType == 4 ? 0x80 : 0x01;
    for (int i = 0; i < 8; i++) {
      writeWord_MD(0x100000, clockHigh);
      dataIn_MD();
      eepbit[i] = (readWord_MD(0x100000) >> bitShift) & 0x1;
      dataOut_MD();
      writeWord_MD(0x100000, clockLow);
    }
  } else if (eepType == 2) {  // Acclaim Type 2
    for (int i = 0; i < 8; i++) {
      writeWord_SDA(0x100000, 0x01);  // sda high
      writeWord_SCL(0x100000, 0x01);  // scl high
      dataIn_MD();
      eepbit[i] = (readWord_MD(0x100000) & 0x1);  // Read 0x100000 with Mask 0x1 (bit 0)
      dataOut_MD();
      writeWord_SDA(0x100000, 0x01);  // sda high
      writeWord_SCL(0x100000, 0x00);  // scl low
    }
  } else if (eepType == 5) {  // Codemasters
    for (int i = 0; i < 8; i++) {
      writeWord_CM(0x180000, 0x03);  // sda high, scl high
      dataIn_MD();
      eepbit[i] = ((readWord_MD(0x1C0000) >> 7) & 0x1);  // Read 0x1C0000 with Mask 0x1 (bit 7)
      dataOut_MD();
      writeWord_CM(0x180000, 0x01);  // sda high, scl low
    }
  }
}

void EepromWriteData(byte data) {
  for (int i = 0; i < 8; i++) {
    if ((data >> 7) & 0x1)  // Bit is HIGH
      EepromSet1();
    else  // Bit is LOW
      EepromSet0();
    data <<= 1;  // rotate to the next bit
  }
  EepromStatus();  // ACK
}

static void finishOrStopEeprom_MD(bool stop) __attribute__((noinline));
static void finishOrStopEeprom_MD(bool stop) {
  if (eepType == 2) {
    writeWord_SDA(0x100000, 0x00);
    writeWord_SCL(0x100000, stop ? 0x01 : 0x00);
    writeWord_SDA(0x100000, 0x01);
    writeWord_SCL(0x100000, stop ? 0x01 : 0x00);
    if (!stop) {
      writeWord_SDA(0x100000, 0x01);
      writeWord_SCL(0x100000, 0x01);
    }
    writeWord_SDA(0x100000, 0x01);
    writeWord_SCL(0x100000, 0x00);
    writeWord_SDA(0x100000, 0x00);
    writeWord_SCL(0x100000, 0x00);
  } else if (eepType == 4) {
    writeWord_MD(0x100000, 0x00);
    writeWord_MD(0x100000, stop ? 0x40 : 0x80);
    writeWord_MD(0x100000, 0xC0);
    writeWord_MD(0x100000, 0x80);
    writeWord_MD(0x100000, 0x00);
  } else if (eepType == 5) {
    writeWord_CM(0x180000, 0x00);
    writeWord_CM(0x180000, stop ? 0x02 : 0x01);
    writeWord_CM(0x180000, 0x03);
    writeWord_CM(0x180000, 0x01);
    writeWord_CM(0x180000, 0x00);
  } else {
    writeWord_MD(0x100000, 0x00);
    writeWord_MD(0x100000, stop ? 0x02 : 0x01);
    writeWord_MD(0x100000, 0x03);
    writeWord_MD(0x100000, 0x01);
    writeWord_MD(0x100000, 0x00);
  }
}

void EepromFinish() {
  finishOrStopEeprom_MD(false);
}

void EepromStop() {
  finishOrStopEeprom_MD(true);
}

void EepromSetAddress(word address) {
  const bool extendedAddress = eepSize > 0x80;
  if (!extendedAddress)
    address <<= 1;
  const byte bitCount = extendedAddress ? 8 : 7;
  for (byte i = 0; i < bitCount; i++) {
    if ((address >> 7) & 0x1)  // Bit is HIGH
      EepromSet1();
    else  // Bit is LOW
      EepromSet0();
    address <<= 1;  // rotate to the next bit
  }
  if (extendedAddress)
    EepromStatus();  // ACK
}


static void addressEepromByte_MD() __attribute__((noinline));
static void addressEepromByte_MD() {
  dataOut_MD();
  if (eepType == 2)
    EepromInit(0);  // Enable EEPROM
  EepromStart();    // START
  if (eepSize > 0x80) {
    EepromDevice();         // DEVICE [1010]
    if (eepSize > 0x800) {  // MODE 3 [24C65]
      EepromSetDeviceAddress(0);
      EepromWriteMode();
      EepromSetAddress(addrhi);        // ADDR [A15..A8]
    } else {                           // MODE 2 [24C02/24C08/24C16]
      EepromSetDeviceAddress(addrhi);  // ADDR [A10..A8]
      EepromWriteMode();
    }
  }
  EepromSetAddress(addrlo);
}

void readEepromByte(word address) {
  addrhi = address >> 8;
  addrlo = address & 0xFF;
  addressEepromByte_MD();
  if (eepSize > 0x80) {
    EepromStart();        // START
    EepromDevice();       // DEVICE [1010]
    if (eepSize > 0x800)  // MODE 3 [24C65]
      EepromSetDeviceAddress(0);
    else                               // MODE 2 [24C02/24C08/24C16]
      EepromSetDeviceAddress(addrhi);  // ADDR [A10..A8]
  }
  EepromReadMode();
  EepromReadData();
  EepromFinish();
  EepromStop();  // STOP
  if (eepType == 2)
    EepromInit(1);  // Disable EEPROM
  // OR 8 bits into byte
  eeptemp = 0;
  for (byte i = 0; i < 8; i++)
    eeptemp = (eeptemp << 1) | eepbit[i];
  sdBuffer[addrlo] = eeptemp;
}

void writeEepromByte(word address) {
  addrhi = address >> 8;
  addrlo = address & 0xFF;
  eeptemp = sdBuffer[addrlo];
  addressEepromByte_MD();
  if (eepSize <= 0x80)
    EepromWriteMode();  // 24C01
  EepromWriteData(eeptemp);
  EepromStop();  // STOP
  if (eepType == 2)
    EepromInit(1);  // Disable EEPROM
}

// Read EEPROM and save to the SD card
static void openMdBackupOutput() __attribute__((noinline));
static void openMdBackupOutput() {
  // write new folder number back to eeprom
  foldern = foldern + 1;
  EEPROM_writeAnything(0, foldern);

  println_Msg(FS(SharedFlashText::textReading));
  display_Update();

  // Open file on sd card
  if (!openNamedOutputFile()) {
    fatalSdError();
  }
}

void readEEP_MD() {
  dataIn_MD();

  // Get name, add extension and convert to char array for sd lib
  createFolder("MD", "SAVE", romName, "eep");

  openMdBackupOutput();
  if (eepSize > 0x100) {  // 24C04+
    for (word currByte = 0; currByte < eepSize; currByte += 256) {
      print_Msg(F("*"));
      display_Update();
      for (int i = 0; i < 256; i++) {
        readEepromByte(currByte + i);
      }
      myFile.write(sdBuffer, 256);
    }
  } else {  // 24C01/24C02
    for (word currByte = 0; currByte < eepSize; currByte++) {
      if ((currByte != 0) && ((currByte + 1) % 16 == 0)) {
        print_Msg(F("*"));
        display_Update();
      }
      readEepromByte(currByte);
    }
    myFile.write(sdBuffer, eepSize);
  }
  // Close the file:
  closeBlankAndClear();
  showSavedToFolder();

  display_Update();
}

void writeEEP_MD() {
  dataOut_MD();

  // Create filepath
  appendPathAndShowWritingProgress();

  // Open file on sd card
  if (openSelectedFileForRead()) {
    if (eepSize > 0x100) {  // 24C04+
      for (word currByte = 0; currByte < eepSize; currByte += 256) {
        myFile.read(sdBuffer, 256);
        for (int i = 0; i < 256; i++) {
          writeEepromByte(currByte + i);
          delay(50);  // DELAY NEEDED
        }
        print_Msg(F("."));
        display_Update();
      }
    } else {  // 24C01/24C02
      myFile.read(sdBuffer, eepSize);
      for (word currByte = 0; currByte < eepSize; currByte++) {
        writeEepromByte(currByte);
        print_Msg(F("."));
        if ((currByte != 0) && ((currByte + 1) % 64 == 0))
          printBlankLine();
        display_Update();  // ON SERIAL = delay(100)
      }
    }
    // Close the file:
    closeBlankAndClear();
    showDoneAndUpdate();
  } else {
    fatalSdError();
  }
  dataIn_MD();
}

//******************************************
// CD Backup RAM Functions
//******************************************
void readBram_MD() {
  dataIn_MD();

  // Get name, add extension and convert to char array for sd lib
  createFolder("MD", "RAM", "Cart", "brm");

  openMdBackupOutput();

  for (unsigned long currByte = 0; currByte < bramSize; currByte += 512) {
    for (int i = 0; i < 512; i++) {
      sdBuffer[i] = readWord_MD(0x300000 + currByte + i);
    }
    writeSdBufferBlock();
  }

  // Close the file:
  closeBlankAndClear();
  showSavedToFolder();

  display_Update();
}

void writeBram_MD() {
  dataOut_MD();

  // Create filepath
  appendPathAndShowWritingProgress();

  // Open file on sd card
  if (openSelectedFileForRead()) {

    // 0x700000-0x7FFFFF: Writes by /LWR latch D0; 1=RAM write enabled, 0=disabled
    writeWord_MD(0x380000, 1);  // Enable BRAM Writes

    for (unsigned long currByte = 0; currByte < bramSize; currByte += 512) {
      readSdBufferBlock();
      for (int i = 0; i < 512; i++) {
        writeWord_MD(0x300000 + currByte + i, sdBuffer[i]);
      }
    }
    writeWord_MD(0x380000, 0);  // Disable BRAM Writes
    // Close the file:
    closeBlankAndClear();
    showDoneAndUpdate();
  } else {
    fatalSdError();
  }
  dataIn_MD();
}

//******************************************
// Realtec Mapper Functions
//******************************************
void writeRealtec(unsigned long address, byte value) {  // Realtec 0x404000 (UPPER)/0x400000 (LOWER)
  dataOut_MD();
  PORTF = address & 0xFF;          // 0x00 ADDR A0-A7
  PORTK = (address >> 8) & 0xFF;   // ADDR A8-A15
  PORTL = (address >> 16) & 0xFF;  //0x20 ADDR A16-A23
  PORTA = 0x00;                    // DATA D8-D15
  PORTH |= (1 << 0);               // /RES HIGH

  PORTH |= (1 << 3);  // CE HIGH
  PORTC = value;
  PORTH &= ~(1 << 4) & ~(1 << 5);  // /UDSW + /LDSW LOW
  PORTH |= (1 << 4) | (1 << 5);    // /UDSW + /LDSW HIGH
  dataIn_MD();
}

void readRealtec_MD() {
  // Set control
  dataIn_MD();

  // Get name, add extension and convert to char array for sd lib
  createFolderAndOpenFile("MD", "ROM", romName, "MD");

  // Realtec Registers
  writeWord_MD(0x201000, 4);  // Number of 128K Blocks 0x402000 (0x201000)
  writeRealtec(0x200000, 1);  // ROM Lower Address 0x400000 (0x200000)
  writeRealtec(0x202000, 0);  // ROM Upper Address 0x404000 (0x202000)

  word d = 0;
  for (unsigned long currBuffer = 0; currBuffer < cartSize / 2; currBuffer += 256) {
    // Blink led
    if (currBuffer % 16384 == 0)
      blinkLED();

    for (int currWord = 0; currWord < 256; currWord++) {
      word myWord = readWord_MD(currBuffer + currWord);
      // Split word into two bytes
      // Left
      sdBuffer[d] = ((myWord >> 8) & 0xFF);
      // Right
      sdBuffer[d + 1] = (myWord & 0xFF);
      d += 2;
    }
    writeSdBufferBlock();
    d = 0;
  }
  // Close the file:
  closeCurrentFile();
}

void printRomSize_MD(int index) {
#ifdef ENABLE_GLOBAL_LOG
  dont_log = true;
#endif
  display_Clear();
  printRomSizeLabel();
  print_Msg(pgm_read_byte(&(MDSize[index])));
  println_Msg(FS(SharedFlashText::textMbit));
#ifdef ENABLE_GLOBAL_LOG
  dont_log = false;
#endif
}

void force_cartSize_MD() {
  cartSize = navigateMenu(0, sizeof(MDSize) - 1, &printRomSize_MD);
  cartSize = pgm_read_byte(&(MDSize[cartSize])) * 131072;
#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
  display.setCursor(0, 56);  // Display selection at bottom
#endif
  printRomSizeLabel();
  print_Msg(cartSize / 131072);
  println_Msg(FS(SharedFlashText::textMbit));
  display_Update();
  delay(1000);
}

// CFI Support
#ifdef ENABLE_FLASH
void eraseFlashCFI_MD() {
  for (byte currChip = 0; currChip < totalChipsCFI; currChip++) {
    print_Msg(F("Erasing Chip"));
    print_Msg(currChip);
    println_Msg("...");
    display_Update();
    eraseFlashCFIChip_MD(currChip);
  }
  display_Clear();
}

void eraseFlashCFIChip_MD(byte currChip) {
  resetFlashCFIChip_MD(currChip);

  dataOut_MD();
  sendCFICommand_MD(currChip, 0x80);
  sendCFICommand_MD(currChip, 0x10);

  dataIn_MD();
  byte statusReg = readFlashCFI_MD(currChip, 0);
  while ((statusReg & 0x80) != 0x80) {
    blinkLED();
    delay(100);
    statusReg = readFlashCFI_MD(currChip, 0);
  }
}

void resetFlashCFI_MD() {
  for (byte currChip = 0; currChip < totalChipsCFI; currChip++) {
    resetFlashCFIChip_MD(currChip);
  }
}

void resetFlashCFIChip_MD(byte currChip) {
  dataOut_MD();
  writeFlashCFI_MD(currChip, 0x555, 0xf0);
  delay(100);
}

void writeCFI_MD() {
  if (openSelectedFileForRead()) {
    // Get rom size from file
    fileSize = myFile.fileSize();
    if (fileSize > totalFlashSizeCFI) {
      print_FatalError(file_too_big_STR);
      return;
    }

    unsigned long flashed = 0;
    byte currChip = 0;
    while (flashed < fileSize) {
      unsigned long toFlash = min(fileSize - flashed, flashSizeCFI[currChip]);
      writeCFIChip_MD(currChip, toFlash, fileSize);
      flashed += toFlash;
      currChip++;
    }

    closeCurrentFile();
  } else {
    fatalSdError();
  }
}

void writeCFIChip_MD(byte currChip, unsigned long toFlash, unsigned long fileSize) {
  display_Clear();
  print_STR(flashing_file_STR, 0);
  print_Msg(filePath);
  println_Msg(FS(SharedFlashText::ellipsis));
  print_Msg(F("Writing"));
  if (currChip == 0 && toFlash == fileSize)  {
    println_Msg("...");
  } else {
    print_Msg(" Chip");
    print_Msg(currChip);
    println_Msg("...");
  }
  display_Update();

  //Initialize progress bar
  uint32_t processedProgressBar = 0;
  uint32_t totalProgressBar = (uint32_t)toFlash / 2;
  startProgressBar(totalProgressBar);

  resetFlashCFIChip_MD(currChip);
  for (unsigned long a = 0; a < toFlash / 2; a += 256) {
    readSdBufferBlock();

    for (int c = 0; c < 256; c++) {
      dataOut_MD();
      sendCFICommand_MD(currChip, 0xa0);

      word currWord = ((sdBuffer[c*2] & 0xFF) << 8) | (sdBuffer[c*2 + 1] & 0xFF);
      writeFlashCFI_MD(currChip, a + c, currWord);

      dataIn_MD();
      byte statusReg = readFlashCFI_MD(currChip, a + c);
      while ((statusReg & 0x80) != (sdBuffer[c*2+1] & 0x80)) {
        statusReg = readFlashCFI_MD(currChip, a + c);
      }
    }

    // update progress bar
    processedProgressBar += 256;
    draw_progressbar(processedProgressBar, totalProgressBar);
  }

  resetFlashCFIChip_MD(currChip);
}

void verifyFlashCFI_MD() {
  // Open file on sd card
  if (openSelectedFileForRead()) {
    // Get rom size from file
    fileSize = myFile.fileSize();
    if (fileSize > totalFlashSizeCFI) {
      print_FatalError(file_too_big_STR);
    }

    unsigned long verified = 0;
    byte currChip = 0;
    while (verified < fileSize) {
      unsigned long toVerify = min(fileSize - verified, flashSizeCFI[currChip]);
      verifyFlashCFIChip_MD(currChip, toVerify);
      verified += toVerify;
      currChip++;
    }

    closeCurrentFile();
  } else {
    showOpenFileErrorAndUpdate();
  }
}

void verifyFlashCFIChip_MD(byte currChip, unsigned long toVerify) {
  print_Msg(F("Verifying Chip"));
  print_Msg(currChip);
  println_Msg(FS(SharedFlashText::ellipsis));
  display_Update();

  blank = 0;
  word d = 0;
  dataIn_MD();
  for (unsigned long a = 0; a < toVerify / 2; a += 256) {
    readSdBufferBlock();

    for (int c = 0; c < 256; c++) {
      word currWord = ((sdBuffer[c*2] & 0xFF) << 8) | (sdBuffer[c*2 + 1] & 0xFF);
      if (readFlashCFI_MD(currChip, a + c) != currWord) {
        blank++;
      }
    }
  }

  if (blank == 0) {
    println_Msg(FS(SharedFlashText::textFlashromVerifiedOK));
    display_Update();
  } else {
    showVerificationErrorCount(blank);
  }
}

void identifyFlashCFI_MD() {
  totalChipsCFI = 0;
  totalFlashSizeCFI = 0;

  if (identifyFlashCFIChip_MD(0) || identifyCFI_29F800_MD(0)) {
    totalFlashSizeCFI += flashSizeCFI[0];
  } else {
    println_Msg(FS(SharedFlashText::textCFIQueryFailed));
    resetFlashCFIChip_MD(0);
    print_STR(press_button_STR, 0);
    updateDisplayAndWait();
    resetArduino();
    return;
  }

  if (totalFlashSizeCFI < 2097152) {
    // Only supports 2 flash chips if the first one is 16Mbit.
    return;
  }

  if (identifySramCFI_MD(1)) {
    println_Msg(F("Chip1 SRAM"));
    display_Update();
    return;
  }

  if (identifyFlashCFIChip_MD(1)) {
    totalFlashSizeCFI += flashSizeCFI[1];
  }
}

bool identifySramCFI_MD(byte currChip) {
  dataIn_MD();
  word firstWord = readFlashCFI_MD(currChip, 0x0);
  dataOut_MD();
  writeFlashCFI_MD(currChip, 0x0, firstWord + 0x0101);
  dataIn_MD();
  word readBack = readFlashCFI_MD(currChip, 0x0);
  dataOut_MD();
  writeFlashCFI_MD(currChip, 0x0, firstWord);
  dataIn_MD();
  // If we were able to change the value, this is a SRAM Chip and not Flash.
  return firstWord != readBack;
}

bool identifyFlashCFIChip_MD(byte currChip) {
  startCFIMode_MD(currChip);
  dataIn_MD();
  char cfiQRYx16[13];
  sprintf(cfiQRYx16, "%02X%02X%02X",
    readFlashCFI_MD(currChip, 0x10),
    readFlashCFI_MD(currChip, 0x11),
    readFlashCFI_MD(currChip, 0x12));

  char cfiID[17];
  unsigned long chipIdHigh = (long(readFlashCFI_MD(currChip, 0x61)) << 16)
        | readFlashCFI_MD(currChip, 0x62);
  unsigned long chipIdLow = (long(readFlashCFI_MD(currChip, 0x63)) << 16)
        | readFlashCFI_MD(currChip, 0x64);
  sprintf(cfiID, "%08lX%08lX", chipIdHigh, chipIdLow);
  chipIdLowCFI[currChip] = chipIdLow;
  chipIdHighCFI[currChip] = chipIdHigh;

  if (currChip == 1 && chipIdLowCFI[0] == chipIdLow && chipIdHighCFI[0] == chipIdHigh) {
    // If the ID matches then this board has only one flash chip
    resetFlashCFIChip_MD(currChip);
    dataIn_MD();
    return false;
  }

  word sizeReg = readFlashCFI_MD(currChip, 0x27);
  unsigned long size = 1L << sizeReg;
  if (strcmp(cfiQRYx16, "515259") != 0) {  // QRY in x16 mode
    // Did not return "QRY", does not support CFI
    return false;
  }

  totalChipsCFI++;
  flashSizeCFI[currChip] = size;
  print_Msg(FS(SharedFlashText::textChip));
  print_Msg(currChip);
  print_Msg(F(" CFI "));
  print_Msg(size >> 17);
  println_Msg(F("MBit x16"));
  print_Msg(F("SN: "));
  println_Msg(cfiID);
  display_Update();

  // Reset flash
  resetFlashCFIChip_MD(currChip);
  dataIn_MD();

  return true;
}

// The 29F800 is compatible with CFI commands but does not offer
// the ID part of CFI so we have to identify it here.
bool identifyCFI_29F800_MD(byte currChip) {
  resetFlashCFIChip_MD(currChip);
  dataOut_MD();
  sendCFICommand_MD(currChip, 0x90);
  dataIn_MD();
  word deviceId = readFlashCFI_MD(currChip, 0x01);
  if (deviceId == 0x2258) {
    totalChipsCFI++;
    flashSizeCFI[currChip] = 1048576;
    print_Msg(FS(SharedFlashText::textChip));
    print_Msg(currChip);
    println_Msg(F(" 8MBit 29F800"));
    display_Update();
    return true;
  }
  return false;
}

void sendCFICommand_MD(byte currChip, byte cmd) {
  writeFlashCFI_MD(currChip, 0x555, 0xaa);
  writeFlashCFI_MD(currChip, 0x2AA, 0x55);
  writeFlashCFI_MD(currChip, 0x555, cmd);
}

void startCFIMode_MD(byte currChip) {
  dataOut_MD();
  writeFlashCFI_MD(currChip, 0x555, 0xf0);  //x16 mode reset command
  delay(500);
  writeFlashCFI_MD(currChip, 0x555, 0xf0);  //Double reset to get out of possible Autoselect + CFI mode
  delay(500);
  writeFlashCFI_MD(currChip, 0x55, 0x98);  //x16 CFI Query command
}

void writeFlashCFI_MD(byte currChip, unsigned long myAddress, word myData) {
  if (currChip == 1) {
    // Pin A20 switches from low to high ROM
    return writeFlash_MD(myAddress | (1L << 20), myData);
  } else {
    return writeFlash_MD(myAddress, myData);
  }
}

word readFlashCFI_MD(byte currChip, unsigned long myAddress) {
  if (currChip == 1) {
    // Pin A20 switches from low to high ROM
    return readFlash_MD(myAddress | (1L << 20));
  } else {
    return readFlash_MD(myAddress);
  }
}

#endif // ENABLE_FLASH

#endif // ENABLE_MD

//******************************************
// End of File
//******************************************
