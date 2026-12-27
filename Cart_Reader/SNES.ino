//******************************************
// SUPER NINTENDO MODULE
//******************************************
#ifdef ENABLE_SNES

#if OPTION_SNES_SD_FASTCRC
#include "SnesSdFastCrc.h"
static bool tryFastROM_SNES(SnesSdFastCrcState& state);
static boolean compareChecksumValue_SNES(uint16_t value, bool supplied);
#endif

/******************************************
  Defines
 *****************************************/
// SNES Hi and LoRom, SA is HI with different Sram dumping
#define EX 4
#define SA 3
#define HI 1
#define LO 0

/******************************************
   Variables
 *****************************************/
// Define SNES Cart Reader Variables
byte romSpeed = 0;  // Header upper nibble: 0 = SlowROM, 3 = FastROM
byte romChips = 0;  // Header byte: 0 = ROM only, 1 = ROM & RAM, 2 = ROM & Save RAM,  3 = ROM & DSP1, 4 = ROM & RAM & DSP1, 5 = ROM & Save RAM & DSP1, 19 = ROM & SFX
// 227 = ROM & RAM & GameBoy data, 243 = CX4, 246 = ROM & DSP2
byte romSizeExp = 0;  // ROM-Size Exponent
boolean NP = false;
byte cx4Type = 0;
byte cx4Map = 0;

/******************************************
  Menu
*****************************************/
// SNES/Nintendo Power SF Memory start menu
static constexpr char snsMenuItem2[] PROGMEM = "SF Memory Cassette";
static constexpr char snsMenuItem3[] PROGMEM = "Satellaview BS-X";
static constexpr char snsMenuItem5[] PROGMEM = "Game Processor RAM";
static constexpr char snsMenuItem6[] PROGMEM = "Flash repro";
#ifdef OPTION_CLOCKGEN_CALIBRATION
static constexpr char snsMenuItem7[] PROGMEM = "Calibrate Clock";
MENU_TABLE(menuOptionsSNS, SharedFlashText::textSnesCartridgeTitle, snsMenuItem2, snsMenuItem3, SharedFlashText::textSufamiTitle, snsMenuItem5, snsMenuItem6, snsMenuItem7);
#else
MENU_TABLE(menuOptionsSNS, SharedFlashText::textSnesCartridgeTitle, snsMenuItem2, snsMenuItem3, SharedFlashText::textSufamiTitle, snsMenuItem5, snsMenuItem6, FSTRING_RESET);
#endif

// SNES menu items
static constexpr char SnesMenuItem4[] PROGMEM = "Test SRAM";
static constexpr char SnesMenuItem6[] PROGMEM = "Force cart type";
MENU_TABLE(menuOptionsSNES, FSTRING_READ_ROM, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, SnesMenuItem4, FSTRING_REFRESH_CART, SnesMenuItem6, FSTRING_RESET);

// Manual config menu items
static constexpr char confMenuItem1[] PROGMEM = "Use header info";
static constexpr char confMenuItem2[] PROGMEM = "4MB LoROM 256K SRAM";
static constexpr char confMenuItem3[] PROGMEM = "4MB HiROM 64K SRAM";
static constexpr char confMenuItem4[] PROGMEM = "6MB ExROM 256K SRAM";
MENU_TABLE(menuOptionsConfManual, confMenuItem1, confMenuItem2, confMenuItem3, confMenuItem4, FSTRING_RESET);

#if (defined(ENABLE_FLASH) && defined(ENABLE_FLASH8))
// Repro menu items
static constexpr char reproMenuItem1[] PROGMEM = "CFI LoROM";
static constexpr char reproMenuItem2[] PROGMEM = "CFI HiROM";
static constexpr char reproMenuItem3[] PROGMEM = "LoROM (P0)";
static constexpr char reproMenuItem4[] PROGMEM = "HiROM (P0)";
static constexpr char reproMenuItem5[] PROGMEM = "ExLoROM (P1)";
static constexpr char reproMenuItem6[] PROGMEM = "ExHiROM (P1)";
MENU_TABLE(menuOptionsRepro, reproMenuItem1, reproMenuItem2, reproMenuItem3, reproMenuItem4, reproMenuItem5, reproMenuItem6, FSTRING_RESET);

// CFI ROM config
static constexpr char reproCFIItem1[] PROGMEM = "1x 2MB";
static constexpr char reproCFIItem2[] PROGMEM = "2x 2MB";
static constexpr char reproCFIItem3[] PROGMEM = "1x 4MB";
static constexpr char reproCFIItem4[] PROGMEM = "2x 4MB";
static constexpr char reproCFIItem5[] PROGMEM = "4x 2MB";
static constexpr char reproCFIItem6[] PROGMEM = "1x 8MB";
MENU_TABLE(menuOptionsReproCFI, reproCFIItem1, reproCFIItem2, reproCFIItem3, reproCFIItem4, reproCFIItem5, reproCFIItem6, FSTRING_RESET);

/* ROM file order
  static const char reproEXItem1[] PROGMEM = "ExROM (CDAB)";
  static const char reproEXItem2[] PROGMEM = "standard (ABCD)";
  static const char* const menuOptionsReproEX[] PROGMEM = { reproEXItem1, reproEXItem2, FSTRING_RESET };
*/

/*boolean reproEXMenu() {
  boolean fileOrder = 0;
  // create menu with title and 3 options to choose from
  unsigned char snsReproEX;
  // Copy menuOptions out of progmem
  snsReproEX = chooseFlashMenuOption(F("ROM file order"), menuOptionsReproEX, 3);

  // wait for user choice to come back from the question box menu
  switch (snsReproEX) {
    case 0:
      fileOrder = 1;
      break;
    case 1:
      fileOrder = 0;
      break;
    case 2:
      resetArduino();
      break;
  }
  return fileOrder;
  }*/

// Setup number of flashroms
void reproCFIMenu() {
  boolean reversed = 1;
  // create menu with title and 7 options to choose from
  unsigned char snsReproCFI;
  // Copy menuOptions out of progmem
  snsReproCFI = chooseFlashMenuOption(F("Select Flash Config"), menuOptionsReproCFI, 7);

  // wait for user choice to come back from the question box menu
  switch (snsReproCFI) {
    case 0:
      setupCFI();
      WRITE_STATE32(flashSize, 2097152);
      writeCFI_Flash(1, 1, 0);
      verifyFlash(1, 1, 0);
      break;

    case 1:
      setupCFI();
      WRITE_STATE32(flashSize, 4194304);
      // Write first rom chip
      writeCFI_Flash(1, 2, 0);
      verifyFlash(1, 2, 0);
      fixedDelayMs<300>();

      // Switch to second ROM chip, see flash.ino low level functions line 811
      // LoROM
      if (mapping == 1)
        mapping = 122;
      // HiROM
      else if (mapping == 2)
        mapping = 222;

      // Write second rom chip
      display_Clear();
      writeCFI_Flash(2, 2, 0);
      verifyFlash(2, 2, 0);
      break;

    case 2:
      setupCFI();
      WRITE_STATE32(flashSize, 4194304);
      writeCFI_Flash(1, 1, 0);
      verifyFlash(1, 1, 0);
      break;

    case 3:
      //reversed = reproEXMenu();
      setupCFI();
      WRITE_STATE32(flashSize, 8388608);
      // Write first rom chip
      writeCFI_Flash(1, 2, reversed);
      verifyFlash(1, 2, reversed);
      fixedDelayMs<300>();

      // Switch to second ROM chip, see flash.ino low level functions line 811
      // LoROM
      if (mapping == 1)
        mapping = 124;
      // HiROM
      else if (mapping == 2)
        mapping = 224;

      // Write second rom chip
      display_Clear();
      writeCFI_Flash(2, 2, reversed);
      verifyFlash(2, 2, reversed);
      break;

    case 4:
      //reversed = reproEXMenu();
      setupCFI();
      WRITE_STATE32(flashSize, 8388608);
      // Write first rom chip
      writeCFI_Flash(1, 4, reversed);
      verifyFlash(1, 4, reversed);
      fixedDelayMs<300>();

      // Switch to second ROM chip, see flash.ino low level functions line 811
      // LoROM
      if (mapping == 1)
        mapping = 122;
      // HiROM
      else if (mapping == 2)
        mapping = 222;

      // Write second rom chip
      display_Clear();
      writeCFI_Flash(2, 4, reversed);
      verifyFlash(2, 4, reversed);

      // Switch to third ROM chip
      // LoROM
      if (mapping == 122)
        mapping = 124;
      // HiROM
      else if (mapping == 222)
        mapping = 224;

      // Write second rom chip
      display_Clear();
      writeCFI_Flash(3, 4, reversed);
      verifyFlash(3, 4, reversed);

      // Switch to fourth ROM chip
      // LoROM
      if (mapping == 124)
        mapping = 142;
      // HiROM
      else if (mapping == 224)
        mapping = 242;

      // Write second rom chip
      display_Clear();
      writeCFI_Flash(4, 4, reversed);
      verifyFlash(4, 4, reversed);
      break;

    case 5:
      //reversed = reproEXMenu();
      setupCFI();
      WRITE_STATE32(flashSize, 8388608);
      writeCFI_Flash(1, 1, reversed);
      verifyFlash(1, 1, reversed);
      break;

    case 6:
      resetArduino();
      break;
  }

  // Prints string out of the common strings array either with or without newline
  print_STR(press_button_STR, 0);
  updateDisplayAndWait();
  resetArduino();
}

// SNES repro menu
void reproMenu() {
  // create menu with title and 7 options to choose from
  unsigned char snsRepro;
  // Copy menuOptions out of progmem
  snsRepro = chooseFlashMenuOption(F("Select Repro Type"), menuOptionsRepro, 7);

  // wait for user choice to come back from the question box menu
  switch (snsRepro) {
    case 0:
      // CFI LoROM
      mapping = 1;
      reproCFIMenu();
      break;

    case 1:
      // CFI HiROM
      mapping = 2;
      reproCFIMenu();
      break;

    case 2:
      // LoRom
      clearAndUpdateDisplay();
      mapping = 1;
      setup_Flash8();
      id_Flash8();
      wait();
      mode = CORE_FLASH8;
      break;

    case 3:
      // HiRom
      clearAndUpdateDisplay();
      mapping = 2;
      setup_Flash8();
      id_Flash8();
      wait();
      mode = CORE_FLASH8;
      break;

    case 4:
      // ExLoRom
      clearAndUpdateDisplay();
      mapping = 124;
      setup_Flash8();
      id_Flash8();
      wait();
      mode = CORE_FLASH8;
      break;

    case 5:
      // ExHiRom
      clearAndUpdateDisplay();
      mapping = 224;
      setup_Flash8();
      id_Flash8();
      wait();
      mode = CORE_FLASH8;
      break;

    case 6:
      resetArduino();
      break;
  }
}
#endif

// SNES start menu
void snsMenu() {
  PcConsole.println(F("[Menu] SNES menu started"));
  // create menu with title and 7 options to choose from
  unsigned char snsCart;
  // Copy menuOptions out of progmem
  snsCart = chooseFlashMenuOption(FS(FSTRING_SELECT_CART_TYPE), menuOptionsSNS, 7);

  // wait for user choice to come back from the question box menu
  switch (snsCart) {
    case 0:
      clearAndUpdateDisplay();
      setup_Snes();
      mode = CORE_SNES;
      break;

#ifdef ENABLE_SFM
    case 1:
      clearAndUpdateDisplay();
      setup_SFM();
      mode = CORE_SFM;
      break;
#endif

#ifdef ENABLE_SV
    case 2:
      clearAndUpdateDisplay();
      setup_SV();
      mode = CORE_SV;
      break;
#endif

#ifdef ENABLE_ST
    case 3:
      clearAndUpdateDisplay();
      setup_ST();
      mode = CORE_ST;
      break;
#endif

#ifdef ENABLE_GPC
    case 4:
      clearAndUpdateDisplay();
      setup_GPC();
      mode = CORE_GPC;
      break;
#endif

#if (defined(ENABLE_FLASH) && defined(ENABLE_FLASH8))
    case 5:
      setup_FlashVoltage();
      reproMenu();
      break;
#endif

    case 6:
#ifdef OPTION_CLOCKGEN_CALIBRATION
      clkcal();
      break;

    case 7:
#endif
      resetArduino();
      break;

    default:
      print_MissingModule();  // does not return
  }
}

// SNES Menu
void snesMenu() {
  // create menu with title and 7 options to choose from
  unsigned char mainMenu;
  // Copy menuOptions out of progmem
  mainMenu = chooseFlashMenuOption(FS(SharedFlashText::textSNESCartReader), menuOptionsSNES, 7);

  // wait for user choice to come back from the question box menu
  switch (mainMenu) {
    case 0:
      {
        display_Clear();
        if (READ_STATE16(numBanks) > 0) {
          // Change working dir to root
          changeToStorageRoot();
          // start reading from cart
          sdHostBegin(1);
          const bool fullProfile = OPTION_VERBOSE_PROFILE && PcLink::connected() && !PcLink::usingPcStorage();
          const uint32_t fullStarted = fullProfile ? micros() : 0;
#if OPTION_SNES_SD_FASTCRC
          SnesSdFastCrcState fastCrc;
          const bool fastDone = tryFastROM_SNES(fastCrc);
          if (!fastDone)
#endif
            readROM_SNES();
          if (!PcLink::usingPcStorage()) {
#if OPTION_SNES_SD_FASTCRC
            if (fastDone) {
              println_Msg(SD_SHARED_FLASH(fastNoReread));
              // Preserve the legacy policy: report an internal checksum
              // error, but still perform DB lookup. print_Error marks the
              // SD result as failed and stops offline Auto.
              compareChecksumValue_SNES(fastCrc.checksum(), true);
              compareCRCWithSource("snes.txt", fastCrc.raw, 1, 0, true);
            } else
#endif
            {
              compare_checksum();
              compareCRC("snes.txt", 0, 1, 0);
            }
          }
#ifdef ENABLE_GLOBAL_LOG
          save_log();
#endif
          if (fullProfile) {
            const uint32_t elapsed = micros() - fullStarted;
            pcPrintSdMetricLine(F("[SNES SD total] elapsed_us="), elapsed);
          }
          sdHostFinish();
          display_Update();
        } else {
          print_Error(UI_TEXT("Does not have ROM"));
        }
      }
      break;

    case 1:
    case 2:
    case 3:
      if (READ_STATE32(sramSize) > 0) {
        display_Clear();
        if (mainMenu == 3) {
          println_Msg(UI_TEXT("Warning:"));
          println_Msg(UI_TEXT("This can erase"));
          println_Msg(UI_TEXT("your save games"));
          printBlankLine();
          printBlankLine();
          println_Msg(UI_TEXT("Press any button to"));
          println_Msg(UI_TEXT("start sram testing"));
          updateDisplayAndWait();
          display_Clear();
        }
        changeToStorageRoot();
        if (mainMenu == 1) {
          sdHostBegin(2);
          readSRAM();
          sdHostFinish();
        } else {
          if (mainMenu == 3) {
            readSRAM();
            eraseSRAM(0x0F);
            eraseSRAM(0xF0);
            writeSRAM(0);
          } else {
            writeSRAM(1);
          }
          unsigned long wrErrors = verifySRAM();
          if (wrErrors != 0) {
            showVerificationErrorCount(wrErrors);
          } else if (mainMenu == 3) {
            printLineAndRefresh(UI_TEXT("Restored OK"));
          } else {
            showVerifiedAndUpdate();
          }
        }
      } else {
        showNoSramError();
      }
      break;

    case 4:
      // For arcademaster1 (Markfrizb) multi-game carts
      // Set reset pin to output (PH0)
      DDRH |= (1 << 0);
      // Switch RST(PH0) to LOW
      PORTH &= ~(1 << 0);

      // Note: It is probably not intended to reset CIC or clocks here
      // But if that's false, uncomment this:
      // stopSnesClocks_resetCic_resetCart();

      showResettingAndUpdate();
      fixedDelayMs<3000>();  // wait 3 secs to switch to next game
      resetArduino();
      break;

    case 5:
      confMenuManual();
      clearAndUpdateDisplay();
      break;

    case 6:
      stopSnesClocks_resetCic_resetCart();
      resetArduino();
      break;
  }
  //printBlankLine();
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

// Menu for manual configuration
void confMenuManual() {
  // create menu with title and 5 options to choose from
  unsigned char subMenu;
  // Copy menuOptions out of progmem
  subMenu = chooseFlashMenuOption(F("Choose mapping"), menuOptionsConfManual, 5);

  // wait for user choice to come back from the question box menu
  switch (subMenu) {
    case 0:
      break;

    case 1:
    case 2:
    case 3: {
      static const uint8_t mappingTypes[] PROGMEM = { LO, HI, EX };
      static const uint8_t bankCounts[] PROGMEM = { 128, 64, 96 };
      static const char mappingNames[][6] PROGMEM = { "LoROM", "HiROM", "ExROM" };
      const byte index = subMenu - 1;
      romType = pgm_read_byte(&mappingTypes[index]);
      numBanks = pgm_read_byte(&bankCounts[index]);
      WRITE_STATE32(sramSize, subMenu == 2 ? 64 : 256);
      strcpy_P(romName, mappingNames[index]);
      break;
    }

    case 4:
      // Reset
      stopSnesClocks_resetCic_resetCart();
      resetArduino();
      break;
  }
}

static uint32_t headerSramSize(byte exponent) __attribute__((noinline));
static uint32_t headerSramSize(byte exponent) {
  const byte shift = byte(exponent + 3);
  if (!exponent || shift >= 32) return 0;
  return 1UL << shift;
}

void stopSnesClocks_resetCic_resetCart() {
  DDRG |= (1 << 1);    // Set cicrstPin(PG1) to Output
  PORTG |= (1 << 1);   // pull high = reset CIC
  DDRH |= (1 << 0);    // Set RST(PH0) pin to Output
  PORTH &= ~(1 << 0);  // Switch RST(PH0) to LOW
  if (i2c_found) {
    clockgen.output_enable(SI5351_CLK1, 0);  // CPU clock
    clockgen.output_enable(SI5351_CLK2, 0);  // CIC clock
    clockgen.output_enable(SI5351_CLK0, 0);  // master clock
  }
}

/******************************************
   Setup
 *****************************************/
void setup_Snes() {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

  // Set cicrstPin(PG1) to Output
  DDRG |= (1 << 1);
  // Output a high signal until we're ready to start
  PORTG |= (1 << 1);
  // Set cichstPin(PG0) to Input
  DDRG &= ~(1 << 0);

  // Set Address Pins to Output
  //A0-A7
  setupSnesBusR49();
  // Activate Internal Pullup Resistors
  //PORTH |= (1 << 4);

  // Set expand(PG5) to Input
  DDRG &= ~(1 << 5);
  // Activate Internal Pullup Resistors
  //PORTG |= (1 << 5);

  // Set Data Pins (D0-D7) to Input
  setupSnesTailR49();
  //PORTJ &= ~(1 << 0);

  // Adafruit Clock Generator
  initializeClockOffset();

  if (i2c_found) {
    // Set clocks to 4Mhz/1Mhz for better SA-1 unlocking
    clockgen.set_freq(100000000ULL, SI5351_CLK1);  // CPU
    clockgen.set_freq(100000000ULL, SI5351_CLK2);  // CIC
    clockgen.set_freq(400000000ULL, SI5351_CLK0);  // EXT

    // Start outputting master clock, CIC clock
    clockgen.output_enable(SI5351_CLK1, 0);  // no CPU clock yet; seems to affect SA-1 success a lot
    clockgen.output_enable(SI5351_CLK2, 1);  // CIC clock (should go before master clock)
    clockgen.output_enable(SI5351_CLK0, 1);  // master clock

    // Wait for clock generator
    clockgen.update_status();
    fixedDelayMs<500>();
  }
#ifdef ENABLE_CLOCKGEN
  else {
    showClockGeneratorMissing();
  }
#endif

  // Start CIC by outputting a low signal to cicrstPin(PG1)
  PORTG &= ~(1 << 1);

  // Wait for CIC reset
  fixedDelayMs<500>();

  // Print all the info
  getCartInfo_SNES();

  if (i2c_found) {
    //Set clocks to standard or else SA-1 sram writing will fail
    clockgen.set_freq(2147727200ULL, SI5351_CLK0);
    clockgen.set_freq(357954500ULL, SI5351_CLK1);
    clockgen.set_freq(307200000ULL, SI5351_CLK2);
  }
}

/******************************************
   I/O Functions
 *****************************************/
// Switch control pins to write
void controlOut_SNES() {
  // Switch RD(PH6) and WR(PH5) to HIGH
  PORTH |= (1 << 6) | (1 << 5);
  // Switch CS(PH3) to LOW
  PORTH &= ~(1 << 3);
}

// Switch control pins to read
void controlIn_SNES() {
  // Switch WR(PH5) to HIGH
  PORTH |= (1 << 5);
  // Switch CS(PH3) and RD(PH6) to LOW
  PORTH &= ~((1 << 3) | (1 << 6));
}

/******************************************
   Low level functions
 *****************************************/
// Write one byte of data to a location specified by bank and address, 00:0000
void writeBank_SNES(byte myBank, word myAddress, byte myData) {
  PORTL = myBank;
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTC = myData;

  // Arduino running at 16Mhz -> one nop = 62.5ns
  // Wait till output is stable
  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WR(PH5) to LOW
  PORTH &= ~(1 << 5);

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
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Switch WR(PH5) to HIGH
  PORTH |= (1 << 5);

  // Leave WR high for at least 50ns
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
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

// Read one byte of data from a location specified by bank and address, 00:0000
byte readBank_SNES(byte myBank, word myAddress) {
  PORTL = myBank;
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;

  // Wait for the Byte to appear on the data bus
  // Arduino running at 16Mhz -> one nop = 62.5ns
  // slowRom is good for 200ns, fastRom is <= 120ns; S-CPU best case read speed: 3.57MHz / 280ns
  // let's be conservative and use 6 x 62.5 = 375ns
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;
  NOP;

  // Read
  byte tempByte = PINC;
  return tempByte;
}

static void readRomBanks_SNES(unsigned int start, unsigned int total, FsFile* file, uint16_t initialAddress) __attribute__((noinline));
static void readRomBanks_SNES(unsigned int start, unsigned int total, FsFile* file, uint16_t initialAddress) {
  uint16_t c = 0;
  uint16_t currByte = initialAddress;

  //Initialize progress bar; the completed bank count fits in an unsigned word.
  uint16_t processedBanks = 0;
  uint32_t totalProgressBar = (uint32_t)(total - start) * 1024;
  startProgressBar(totalProgressBar);
  const bool physicalSd = !file->isPc() && !PcLink::usingPcStorage();

  for (word currBank = start; currBank < total; currBank++) {
    PORTL = currBank;

    // Blink led
    blinkLED();

    currByte = initialAddress;
    while (1) {
      c = 0;
      while (c < 512) {
        PORTF = (currByte & 0xFF);
        PORTK = ((currByte >> 8) & 0xFF);

        // Wait for the Byte to appear on the data bus
        // Arduino running at 16Mhz -> one nop = 62.5ns
        // slowRom is good for 200ns, fastRom is <= 120ns; S-CPU best case read speed: 3.57MHz / 280ns
        // let's be conservative and use 6 x 62.5 = 375ns
        NOP;
        NOP;
        NOP;
        NOP;
        NOP;
        NOP;

        sdBuffer[c] = PINC;
        c++;
        currByte++;
      }
      file->write(sdBuffer, 512);
      // The bank start already toggles LED; only interior 16 KiB boundaries
      // need further toggles on SD. Preserve PC-storage cadence.
      if (!physicalSd || (currByte && !(uint16_t(currByte) & 0x3FFFu))) blinkLED();

      // exit while(1) loop once the uint16_t currByte overflows from 0xffff to 0 (current bank is done)
      if (currByte == 0) break;
    }

    // update progress bar
    drawSdRomProgress((uint32_t)(++processedBanks) * 1024, totalProgressBar);
  }
}

void readLoRomBanks(unsigned int start, unsigned int total, FsFile* file) {
  readRomBanks_SNES(start, total, file, 32768);
}

void readHiRomBanks(unsigned int start, unsigned int total, FsFile* file) {
  readRomBanks_SNES(start, total, file, 0);
}

/******************************************
  SNES ROM Functions
******************************************/
static void showChecksumP17_SNES() __attribute__((noinline));
static void showChecksumP17_SNES() {
  print_Msg(FS(FSTRING_CHECKSUM));
  showChecksumAndUpdate();
}

static void showCorruptSnesHeader() __attribute__((noinline));
static void showCorruptSnesHeader() {
  clearAndPrintFlashLine(FS(SharedFlashText::textERROR));
  println_Msg(UI_SHARED(textRomHeaderCorrupt));
  println_Msg(UI_SHARED(textOrMissing));
}

void getCartInfo_SNES() {
  boolean manualConfig = 0;

  //Prime SA1 cartridge
  PORTL = 192;
  for (uint16_t currByte = 0; currByte < 1024; currByte++) {
    PORTF = currByte & 0xFF;
    PORTK = currByte >> 8;

    // Wait for the Byte to appear on the data bus
    // Arduino running at 16Mhz -> one nop = 62.5ns
    // slowRom is good for 200ns, fastRom is <= 120ns; S-CPU best case read speed: 3.57MHz / 280ns
    // let's be conservative and use 6 x 62.5 = 375ns
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
  }

  // Print start page
  if (checkcart_SNES() == 0) {
    // Checksum either corrupt or 0000
    manualConfig = 1;
    errorLvl = 1;
    rgbLed(red_color);

    showCorruptSnesHeader();
    printBlankLine();
    printBlankLine();
    println_Msg(UI_SHARED(textPressButtonFor));
    println_Msg(UI_TEXT("manual configuration"));
    println_Msg(UI_TEXT("or powercycle if SA1"));
    updateDisplayAndWait();
    // Wait() clears errors but in this case we still have an error
    errorLvl = 1;
  }

  display_Clear();
  showRomNameLine();

  showRomRevision();

  print_Msg(UI_SHARED(textType));
  if (READ_STATE16(romType) == HI)
    print_Msg(UI_SHARED(textHiROM));
  else if (READ_STATE16(romType) == LO)
    print_Msg(UI_SHARED(textLoROM));
  else if (READ_STATE16(romType) == EX)
    print_Msg(UI_TEXT("ExHiRom"));
  else
    print_Msg(READ_STATE16(romType));
  print_Msg(FS(FSTRING_SPACE));
  if (romSpeed == 0)
    println_Msg(UI_SHARED(textSlowROM));
  else if (romSpeed == 2)
    println_Msg(UI_SHARED(textSlowROM));
  else if (romSpeed == 3)
    println_Msg(UI_TEXT("FastROM"));
  else
    printSmallNumberLine(romSpeed);

  print_Msg(UI_TEXT("ICs: ROM "));
  struct SnesChipText {
    char s0[sizeof("ONLY")];
    char s3[sizeof("DSP1")];
    char s4[sizeof("DSP1 RAM")];
    char s5[sizeof("DSP1 SAVE")];
    char s6[sizeof("SuperFX")];
    char s7[sizeof("SA1 RAM")];
    char s8[sizeof("SA1 RAM BATT")];
    char s9[sizeof("SDD1")];
    char s10[sizeof("SDD1 BATT")];
    char s11[sizeof("SRTC RAM BATT")];
    char s12[sizeof("RAM GBoy")];
    char s13[sizeof("CX4")];
    char s14[sizeof("DSP2")];
    char s15[sizeof("SPC RAM BATT")];
    char s16[sizeof("SPC RAM RTC")];
  };
  static_assert(sizeof(SnesChipText) <= 256, "Offsets must fit in one byte");
  static const SnesChipText chipText PROGMEM = {
    "ONLY",
    "DSP1",
    "DSP1 RAM",
    "DSP1 SAVE",
    "SuperFX",
    "SA1 RAM",
    "SA1 RAM BATT",
    "SDD1",
    "SDD1 BATT",
    "SRTC RAM BATT",
    "RAM GBoy",
    "CX4",
    "DSP2",
    "SPC RAM BATT",
    "SPC RAM RTC",
  };
  struct ChipLabel { byte id; byte offset; };
  static const ChipLabel chipLabels[] PROGMEM = {
    {0, offsetof(SnesChipText, s0)},
    {1, offsetof(SnesChipText, s4) + sizeof("DSP1 ") - 1},
    {2, offsetof(SnesChipText, s5) + sizeof("DSP1 ") - 1},
    {3, offsetof(SnesChipText, s3)},
    {4, offsetof(SnesChipText, s4)},
    {5, offsetof(SnesChipText, s5)},
    {19, offsetof(SnesChipText, s6)},
    {20, offsetof(SnesChipText, s6)},
    {21, offsetof(SnesChipText, s6)},
    {26, offsetof(SnesChipText, s6)},
    {52, offsetof(SnesChipText, s7)},
    {53, offsetof(SnesChipText, s8)},
    {67, offsetof(SnesChipText, s9)},
    {69, offsetof(SnesChipText, s10)},
    {85, offsetof(SnesChipText, s11)},
    {227, offsetof(SnesChipText, s12)},
    {243, offsetof(SnesChipText, s13)},
    {246, offsetof(SnesChipText, s14)},
    {245, offsetof(SnesChipText, s15)},
    {249, offsetof(SnesChipText, s16)}
  };
  byte chipIndex = 0;
  for (; chipIndex < sizeof(chipLabels) / sizeof(chipLabels[0]); ++chipIndex) {
    if (romChips == pgm_read_byte(&chipLabels[chipIndex].id)) break;
  }
  if (chipIndex < sizeof(chipLabels) / sizeof(chipLabels[0])) {
    println_Msg(FS(reinterpret_cast<const char*>(&chipText) + pgm_read_byte(&chipLabels[chipIndex].offset)));
    if (romChips == 52 || romChips == 53) romType = SA;
  } else {
    printBlankLine();
  }


  printRomSizeLabel();
  if ((READ_STATE16(romSize) >> 3) < 1) {
    print_Msg(1024 * READ_STATE16(romSize) >> 3);
    print_Msg(FS(SharedFlashText::unitKBWithSpace));
  } else {
    print_Msg(READ_STATE16(romSize) >> 3);
    print_Msg(FS(SharedFlashText::unitMBWithSpace));
  }
  print_Msg(F(" ("));
  printSmallNumber(READ_STATE16(numBanks));
  println_Msg(UI_TEXT(" banks)"));

  //print_Msg(F("Chips: "));
  //println_Msg(romChips);

  print_Msg(UI_SHARED(textSaveSize));
  print_Msg(READ_STATE32(sramSize) >> 3);
  println_Msg(FS(SharedFlashText::unitKBWithSpace));

  showChecksumP17_SNES();

  // Wait for user input
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
#endif
#ifdef ENABLE_SERIAL
  printSpaceLine();
#endif

  // Start manual config
  if (manualConfig == 1) {
    confMenuManual();
  }
}

static bool snesSaveTitleIsUnique(const char* headerCrc) {
  char key[16];
  formatTextPair(key, sizeof(key), PSTR(",%s,%s,"), checksumStr, headerCrc);
  uint8_t line = 0;
  uint8_t column = 0;
  bool match = true;
  while (availableInCurrentFile()) {
    const int count = readIntoSdBuffer(sizeof(sdBuffer));
    if (count <= 0)
      return false;
    for (int i = 0; i < count; ++i) {
      const byte c = sdBuffer[i];
      if (c == '\n') {
        if (++line == 3) line = 0;
        column = 0;
        match = true;
      } else if (line == 1 && column < 23) {
        if (column >= 8 && c != key[column - 8])
          match = false;
        if (++column == 23 && match)
          return false;
      }
    }
  }
  return true;
}

static void readSnesDbField(char* dest, byte count) __attribute__((noinline));
static void readSnesDbField(char* dest, byte count) {
  while (count--) *dest++ = char(readCurrentFileByte());
  *dest = 0;
}

static byte readSnesDbDecimalP41(byte count) __attribute__((noinline));
static byte readSnesDbDecimalP41(byte count) {
  byte value = 0;
  do {
    value = value * 10 + (readCurrentFileByte() - '0');
  } while (--count);
  return value;
}

void checkAltConf(char crcStr[9]) {
  static const char correctionArrow[] PROGMEM = " -> ";
  char tempStr2[5];
  char tempStr3[9];

  if (myFile.open("snes.txt", O_READ)) {
    // Get cart info
    showSearchingDatabase();
    showChecksumP17_SNES();

    bool unique = true;
    bool indexedLookup = myFile.isPc() && PcLink::hasHostSnesLookup();
    if (myFile.isPc()) {
      char pcQuery[14];
      formatTextPair(pcQuery, sizeof(pcQuery), PSTR("%s,%s"), checksumStr, crcStr);
      myFile.findRecord(255, pcQuery, nullptr, &unique);
    } else {
      char query[13];
      memcpy(query, checksumStr, 4);
      memcpy(query + 4, crcStr, 9);
      seekIndexedTextP55(myFile, true, query, nullptr, &unique, false);
      indexedLookup = true;
    }
    while (availableInCurrentFile()) {
      const uint32_t titlePosition = currentFilePosition();
      // Skip first line with name
      skipCurrentDbLine();

      // Skip over the CRC checksum
      skipDatabaseBytes(9);

      // Get internal ROM checksum as string
      readSnesDbField(tempStr2, 4);

      // Check if checksum string is a match else go to next entry in database
      if (strcmp(tempStr2, checksumStr) == 0) {
        // Skip the , in the file
        skipDatabaseBytes(1);

        // Read the CRC32 of the SNES header out of database
        readSnesDbField(tempStr3, 8);

        print_Msg(UI_TEXT("Header CRC32: "));
        println_Msg(tempStr3);
        display_Update();

        // Skip the , in the file
        skipDatabaseBytes(1);

        // Read file size
        byte romSize2 = readSnesDbDecimalP41(2);

        // Skip the , in the file
        skipDatabaseBytes(1);

        // Read number of banks
        byte numBanks2 = readSnesDbDecimalP41(3);

        // skip CRLF
        skipDatabaseBytes(2);
        // skip third empty line
        skipCurrentDbLine();

        // Some games have the same checksum, so compare CRC32 of header area with database too
        if (strcmp(tempStr3, crcStr) == 0) {
          if ((indexedLookup ? unique : snesSaveTitleIsUnique(crcStr)) && myFile.seekSet(titlePosition)) {
            readCurrentDbLine(fileName, FILENAME_LENGTH);
            setDbSaveTitle(fileName);
          }
          printLineAndRefresh(UI_TEXT("Found"));
          // Game found, check if ROM sizes differ but only change ROM size if non- standard size found in database, else trust the header to be right and the database to be wrong
          if (((romSize != romSize2) || (numBanks != numBanks2)) && (romSize2 && strchr_P(PSTR("\x0a\x0c\x14\x18\x28\x30"), romSize2))) {
            // Correct size
            println_Msg(UI_TEXT("Correcting size"));
            print_Msg(FS(FSTRING_SIZE));
            printSmallNumber(READ_STATE16(romSize));
            print_Msg(FS(correctionArrow));
            printSmallNumber(romSize2);
            println_Msg(FS(SharedFlashText::textMbit + 1));
            print_Msg(UI_SHARED(textBanks));
            printSmallNumber(READ_STATE16(numBanks));
            print_Msg(FS(correctionArrow));
            printSmallNumberLine(numBanks2);
            display_Update();
            fixedDelayMs<1000>();
            romSize = romSize2;
            numBanks = numBanks2;
          }
          break;
        }
      }
      // If no match go to next entry
      else {
        // skip rest of line
        skipDatabaseBytes(18);
        // skip third empty line
        skipCurrentDbLine();
      }
    }
    // Close the file:
    closeCurrentFile();
  }
}

// Read header
static word normalHeaderBankCount() __attribute__((noinline));
static word normalHeaderBankCount() {
  // Match the baseline AVR code: double the word, then double again for LoROM.
  // Keep unsigned 16-bit wrap for every value supplied by a malformed header.
  word banks = word(READ_STATE16(romSize) * 2U);
  if (READ_STATE16(romType) != HI) banks = word(banks * 2U);
  return banks;
}

boolean checkcart_SNES() {
  dbSaveTitle[0] = '\0';
  // set control to read
  dataIn();

  uint16_t headerStart = 0xFFB0;
  byte snesHeader[80];
  PORTL = 0;
  for (uint16_t c = 0, currByte = headerStart; c < 80; c++, currByte++) {
    PORTF = (currByte & 0xFF);
    PORTK = ((currByte >> 8) & 0xFF);

    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;
    NOP;

    snesHeader[c] = PINC;
  }

  // Calculate CRC32 of header
  char crcStr[9];
  formatFixedHex(crcStr, calculateCRC(snesHeader, 80), 8);

  // Get Checksum as string
  formatWordHex(checksumStr, (uint16_t(snesHeader[0xFFDF - headerStart]) << 8) | snesHeader[0xFFDE - headerStart]);

  romType = snesHeader[0xFFD5 - headerStart];
  if ((READ_STATE16(romType) >> 5) != 1) {  // Detect invalid romType byte due to too long ROM name (22 chars)
    romType = LO;             // LoROM   // Krusty's Super Fun House (U) 1.0 & Contra 3 (U)
  } else if (READ_STATE16(romType) == 0x35) {
    romType = EX;  // Check if ExHiROM
  } else if (READ_STATE16(romType) == 0x3A) {
    romType = HI;                                 // Check if SPC7110
  } else if (strcmp_P(checksumStr, PSTR("3BB0")) == 0) {  // invalid romType due to too long ROM name (Yuyu no Quiz de GO!GO!)
    romType = LO;
  } else {
    romType &= 1;  // Must be LoROM or HiROM
  }

  // Check RomSpeed
  romSpeed = (snesHeader[0xFFD5 - headerStart] >> 4);

  // Check RomChips
  romChips = snesHeader[0xFFD6 - headerStart];

  if (romChips == 69 || romChips == 67) {
    const byte size = romChips == 69 ? 48 : 32;
    romSize = size;
    numBanks = size * 2;
    romType = HI;
  } else if (romChips == 243) {
    cx4Type = snesHeader[0xFFC9 - headerStart] & 0xF;
    if (cx4Type == 2 || cx4Type == 3) {
      const byte size = 4 * (cx4Type + 1);
      romSize = size;
      numBanks = size * 4;
    }
  } else if (READ_STATE16(romType) == HI && (romChips == 245 || romChips == 249)) {
    const byte size = romChips == 245 ? 24 : 40;
    romSize = size;
    numBanks = size * 2;
  } else {
    // Check RomSize
    byte romSizeExp = snesHeader[0xFFD7 - headerStart] - 7;
    romSize = headerRomSizeFromExponent(romSizeExp);

    if ((READ_STATE16(romType) == EX) || (READ_STATE16(romType) == SA)) {
      numBanks = long(READ_STATE16(romSize)) * 2;
    } else {
      numBanks = normalHeaderBankCount();
    }
  }

  //Check SD card for alt config, pass CRC32 of snesHeader but filter out 0000 and FFFF checksums
  if (headerChecksumAllowsDatabase()) {
    checkAltConf(crcStr);
  }

  // Get name
  byte myLength = buildRomName(romName, &snesHeader[0xFFC0 - headerStart], 21);

  // If name consists out of all japanese characters use game code
  if (myLength == 0) {
    // Get rom code
    char* out = romName + 5;
    for (byte i = 0; i < 4; ++i) {
      byte code = snesHeader[0xFFB2 + i - headerStart];
      if ((code >= '0' && code <= '9') || (code >= 'A' && code <= 'z'))
        *out++ = code;
    }
    if (out == romName + 5) {
      setUnknownPrefixR49(romName);
      romName[7] = 0;
    } else {
      memcpy_P(romName, shvcCodePrefix, 5);
      *out = 0;
    }
  }

  // Read sramSizeExp
  byte sramSizeExp;
  if ((romChips == 19) || (romChips == 20) || (romChips == 21) || (romChips == 26)) {
    // SuperFX
    if (snesHeader[0xFFDA - headerStart] == 0x33) {
      sramSizeExp = snesHeader[0xFFBD - headerStart];
    } else {
      if (strncmp_P(romName, PSTR("STARFOX2"), 8) == 0) {
        sramSizeExp = 6;
      } else {
        sramSizeExp = 5;
      }
    }
  } else {
    // No SuperFX
    sramSizeExp = snesHeader[0xFFD8 - headerStart];
  }

  // Calculate sramSize
  // Fail states usually have sramSizeExp at 255 (no cart inserted, SA-1 failure, etc)
  WRITE_STATE32(sramSize, sramSizeExp == 255 ? 0 : headerSramSize(sramSizeExp));

  // Check Cart Country
  //int cartCountry = snesHeader[0xFFD9 - headerStart];

  // ROM Version
  romVersion = snesHeader[0xFFDB - headerStart];

  // The two checksum words must be bitwise complements, and checksum
  // itself must be nonzero. checksumStr was formatted from these same bytes.
  return (byte(snesHeader[0xFFDC - headerStart] ^ snesHeader[0xFFDE - headerStart]) == 0xFF) &&
         (byte(snesHeader[0xFFDD - headerStart] ^ snesHeader[0xFFDF - headerStart]) == 0xFF) &&
         (snesHeader[0xFFDE - headerStart] | snesHeader[0xFFDF - headerStart]);
}

unsigned int calc_checksum(char* fileName, char* folder) {
  unsigned int calcChecksum = 0;
  unsigned int calcChecksumChunk = 0;
  int calcFilesize = 0;
  unsigned long i = 0;
  unsigned long j = 0;

  if (strcmp(folder, "root") != 0)
    sd.chdir(folder);

  // If file exists
  if (openNamedFileForRead()) {
    calcFilesize = currentFileLength() * 8 / 1024 / 1024;

    // Nintendo Power (SF Memory Cassette)
    // Read up to 0x60000 then add FFs to 0x80000
    if (NP == true) {
      for (uint16_t block = 0; block < (0x60000 / 512); ++block) {
        calcChecksumChunk += checksumSdBlock();
      }
      calcChecksum = calcChecksumChunk;
      calcChecksum += 0xF47C;  // FFs from 0x60000-0x80000
    } else if ((calcFilesize == 10) || (calcFilesize == 12) || (calcFilesize == 20) || (calcFilesize == 24)) {
      unsigned long calcBase = 0;
      unsigned long calcMirror = 0;
      byte calcMirrorCount = 0;
      if (calcFilesize > 16)
        calcBase = 2097152;
      else
        calcBase = 1048576;
      calcMirror = currentFileLength() - calcBase;
      calcMirrorCount = calcBase / calcMirror;

      // Momotarou Dentetsu Happy Fix 3MB (24Mbit)
      if ((calcFilesize == 24) && (romChips == 245)) {
        for (i = 0; i < (currentFileLength() / 512); i++) {
          calcChecksumChunk += checksumSdBlock();
        }
        calcChecksum = 2 * calcChecksumChunk;
      } else {
        // Base 8/16 Mbit chunk
        for (j = 0; j < (calcBase / 512); j++) {
          calcChecksumChunk += checksumSdBlock();
        }
        calcChecksum = calcChecksumChunk;
        calcChecksumChunk = 0;
        // Add the mirrored chunk
        for (j = 0; j < (calcMirror / 512); j++) {
          calcChecksumChunk += checksumSdBlock();
        }
        calcChecksum += calcMirrorCount * calcChecksumChunk;
      }
    } else if (((calcFilesize == 40) && (romChips == 85)) || calcFilesize == 48) {
      // Daikaijuu Monogatari 2 (5MB), Star Ocean/Tales of Phantasia (6MB)
      for (uint16_t block = 0; block < (4194304 / 512); ++block) {
        calcChecksumChunk += checksumSdBlock();
      }
      calcChecksum = calcChecksumChunk;
      calcChecksumChunk = 0;
      const uint16_t mirrorBlocks = calcFilesize == 40 ? (1048576UL / 512) : (2097152UL / 512);
      for (uint16_t block = 0; block < mirrorBlocks; ++block) {
        calcChecksumChunk += checksumSdBlock();
      }
      if (calcFilesize == 40)
        calcChecksum += 4 * calcChecksumChunk;
      else
        calcChecksum += 2 * calcChecksumChunk;
    } else {
      //calcFilesize == 2 || 4 || 8 || 16 || 32 || 40 || etc
      for (i = 0; i < (currentFileLength() / 512); i++) {
        calcChecksumChunk += checksumSdBlock();
        calcChecksum = calcChecksumChunk;
      }
    }
    closeCurrentFile();
    resetStorageDirectory();
    return (calcChecksum);
  } else {
    // Else show error
    print_Error(UI_SHARED(textDUMPROM1ST));
    return 0;
  }
}

#if OPTION_SNES_SD_FASTCRC
static boolean compareChecksumValue_SNES(uint16_t value, bool supplied) {
#else
boolean compare_checksum() {
#endif
  printAndRefresh(UI_TEXT("Checksum... "));

  char calcsumStr[5];
#if OPTION_SNES_SD_FASTCRC
  formatWordHex(calcsumStr, supplied ? value : calc_checksum(fileName, folder));
#else
  formatWordHex(calcsumStr, calc_checksum(fileName, folder));
#endif
  print_Msg(calcsumStr);

  if (strcmp(calcsumStr, checksumStr) == 0) {
    printLineAndRefresh(UI_SHARED(textOK));
    return 1;
  } else {
    showInvalidChecksumTail();
    display_Update();
    return 0;
  }
}

#if OPTION_SNES_SD_FASTCRC
boolean compare_checksum() {
  return compareChecksumValue_SNES(0, false);
}
#endif

// Read rom to SD card
static uint16_t sharedRetryAddressR40_SNES;

static void readLoRomRetryWord_SNES(uint8_t* output) {
  for (uint8_t i = 0; i < 2; ++i) {
    const uint16_t address = sharedRetryAddressR40_SNES++;
    PORTF = (uint8_t)address;
    PORTK = (uint8_t)(address >> 8);
    NOP; NOP; NOP; NOP; NOP; NOP;
    output[i] = PINC;
  }
}

// SA-1 and standard HiROM both expose their linear ROM image through
// banks C0-FF. Re-establish the bank and 16-bit address for every 512-byte
// retry chunk, including the transition from one 64 KiB bank to the next.
static void beginC0BankRetry_SNES(uint32_t offset) {
  PORTL = (uint8_t)(0xC0U + (offset >> 16));
  sharedRetryAddressR40_SNES = (uint16_t)offset;
}


// LoROM layouts used by the legacy reader:
// 0 = banks 00+, 1 = banks 80+ for ROMs larger than 3 MiB,
// 2 = the 24-Mbit Derby Stallion/Sound Novel split (00-3F, 80-9F).
static uint8_t loRomRetryLayout;
static void beginExtendedLoRomRetry_SNES(uint32_t offset) {
  const uint32_t bankIndex = offset >> 15;
  uint8_t bank = (uint8_t)bankIndex;
  if (loRomRetryLayout == 1) {
    bank = (uint8_t)(0x80U + bankIndex);
  } else if (loRomRetryLayout == 2 && bankIndex >= 64) {
    bank = (uint8_t)(0x80U + bankIndex - 64U);
  }
  PORTL = bank;
  sharedRetryAddressR40_SNES = (uint16_t)(0x8000U | (offset & 0x7fffU));
}


// ExHiROM retains the legacy physical bank sequence C0-FF then 00-3F.
// The byte cast intentionally matches PORTL's 8-bit bank output.

// S-RTC uses C0-FF for the first 4 MiB and 40+ for the remaining banks,
// matching the two readHiRomBanks() calls in the legacy path.
static void beginSrtcRetry_SNES(uint32_t offset) {
  if (offset < 0x400000UL) {
    PORTL = (uint8_t)(0xC0U + (offset >> 16));
  } else {
    PORTL = (uint8_t)(offset >> 16);
  }
  sharedRetryAddressR40_SNES = (uint16_t)offset;
}


static void setBusInput_SNES() __attribute__((noinline));
static void setBusInput_SNES() {
  dataIn();
  controlIn_SNES();
}

static void writeSnesRegister_SNES(word address, byte value) {
  dataOut();
  controlOut_SNES();
  writeBank_SNES(0, address, value);
  setBusInput_SNES();
}

// S-DD1's legacy reader selects one 1 MiB ROM page in the F0-FF window
// using SOMap ($4807), then reads all sixteen 64 KiB banks from that page.
static uint8_t sdd1RetryMap = 0xff;
static void beginSdd1Retry_SNES(uint32_t offset) {
  const uint8_t map = (uint8_t)(offset >> 20);
  if (map != sdd1RetryMap) {
    writeSnesRegister_SNES(0x4807, map);
    sdd1RetryMap = map;
  }
  PORTL = (uint8_t)(0xF0U + ((offset >> 16) & 0x0fU));
  sharedRetryAddressR40_SNES = (uint16_t)offset;
}


static uint8_t spc7110OriginalDMap;
static uint8_t spc7110OriginalEMap;
static uint8_t spc7110OriginalFMap;
static uint8_t spc7110OriginalSramMap;
static uint8_t spc7110RetryMode = 0xff;

// SPC7110 exposes D0-DF, E0-EF and F0-FF as separate 1 MiB windows.
// Reapply the captured baseline and the appropriate F-window page whenever
// the requested frame moves to a different part of the ROM.
static void __attribute__((noinline)) restoreSpcPairR63_SNES() {
  writeSnesRegister_SNES(0x4831, spc7110OriginalDMap);
  writeSnesRegister_SNES(0x4832, spc7110OriginalEMap);
}

static void setSpc7110RetryMode_SNES(uint8_t mode) {
  if (mode == spc7110RetryMode) return;
  const uint8_t fMap = (mode == 2) ? 3 : spc7110OriginalFMap;
  const uint8_t sramMap = (mode == 0) ? spc7110OriginalSramMap : 0xff;
  restoreSpcPairR63_SNES();
  writeSnesRegister_SNES(0x4833, fMap);
  writeSnesRegister_SNES(0x4834, sramMap);
  spc7110RetryMode = mode;
}

static void beginSpc7110Retry_SNES(uint32_t offset) {
  uint8_t bank;
  if (offset < 0x100000UL) {
    setSpc7110RetryMode_SNES(0);
    bank = (uint8_t)(0xC0U + (offset >> 16));
  } else if (offset < 0x200000UL) {
    setSpc7110RetryMode_SNES(0);
    bank = (uint8_t)(0xD0U + ((offset - 0x100000UL) >> 16));
  } else if (offset < 0x300000UL) {
    setSpc7110RetryMode_SNES(1);
    bank = (uint8_t)(0xE0U + ((offset - 0x200000UL) >> 16));
  } else if (offset < 0x400000UL) {
    setSpc7110RetryMode_SNES(1);
    bank = (uint8_t)(0xF0U + ((offset - 0x300000UL) >> 16));
  } else {
    setSpc7110RetryMode_SNES(2);
    bank = (uint8_t)(0xF0U + ((offset - 0x400000UL) >> 16));
  }
  PORTL = bank;
  sharedRetryAddressR40_SNES = (uint16_t)offset;
}

static void writeCx4Mapping_SNES(byte value) __attribute__((noinline));
static void writeCx4Mapping_SNES(byte value) {
  writeSnesRegister_SNES(0x7F52, value);
}
static void prepareCx4Mapping_SNES() __attribute__((noinline));
static void prepareCx4Mapping_SNES() {
  cx4Map = readBank_SNES(0, 32594);
  if ((cx4Type == 2) && (cx4Map != 0)) {
    writeCx4Mapping_SNES(0);
  } else if ((cx4Type == 3) && (cx4Map == 0)) {
    writeCx4Mapping_SNES(1);
  }
}

static bool isSplitLoRomChecksum() {
  if (checksumStr[0]=='C') return strcmp_P(checksumStr+1,PSTR("C86"))==0;
  return strcmp_P(checksumStr,PSTR("A77B"))==0;
}

#if OPTION_SNES_SD_FASTCRC || OPTION_SD_ROM_WRITE_FAST
static bool planLinearSdROM_SNES(SnesSdFastRomPlan& plan);
static bool planLinearSdROM_SNES(SnesSdFastRomPlan& plan) {
  return snesSdFastRomPlan(READ_STATE16(romType) == LO, READ_STATE16(romType) == HI, NP, romChips,
                         READ_STATE16(numBanks), READ_STATE16(romSize),
                         READ_STATE16(romType) == LO && READ_STATE16(numBanks) == 96 && isSplitLoRomChecksum(),
                         plan, READ_STATE16(romType) == SA);
}
#endif
#if OPTION_SNES_SD_FASTCRC
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && defined(__AVR_ATmega2560__) && OPTION_SNES_SD_PREFETCH
#define SNES_SD_FUSED_PREFETCH 1
// Synchronous driver callback; the pointed-to candidate lives on the
// calling stack until finishPhysicalWritePrefetch clears the hook.
static SdFastCrcCandidate* snesSdCandidate;
static void sendPrefetchFastSd_SNES(const uint8_t* src, uint8_t* dst, uint32_t address) {
#if OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL
  if (const uint32_t* table = PcLink::sdFastPrefetchRamTable()) {
    snesSdCandidate->raw = snesSdFastCrcRamSend512(src, dst, uint16_t(address),
        snesSdCandidate->raw, table, &snesSdCandidate->sum);
    return;
  }
#endif
  snesSdCandidate->raw = snesSdFastCrcSend512(src, dst, uint16_t(address),
      snesSdCandidate->raw, PcLink::crc32FlashTable(), &snesSdCandidate->sum);
}
#else
#define SNES_SD_FUSED_PREFETCH 0
#endif

static bool readFastRomBanks_SNES(const SnesSdFastRomPlan& plan, SnesSdFastCrcState& state,
                                  bool preallocated) {
#if SNES_SD_FUSED_PREFETCH
  uint8_t* extra = preallocated && sd.physicalDedicatedSpi() ?
      PcLink::acquireSdFastPrefetch(OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL,
                                   OPTION_SD_FASTCRC_BORROW_PC_BUFFER) : nullptr;
  if (extra) sdHostCrcTable(PcLink::sdFastPrefetchRamTable() != nullptr);
  uint32_t fused = 0, misses = 0;
#else
  (void)preallocated;
#endif
  const uint32_t progressTotal = uint32_t(plan.endBank - plan.firstBank) * 1024UL;
  uint16_t processedBanks = 0;
  startProgressBar(progressTotal);
  bool ok = true;
  for (uint16_t bank = plan.firstBank; ok && bank < plan.endBank; ++bank) {
    PORTL = uint8_t(bank);
    blinkLED();
    uint16_t address = plan.firstAddress;
    uint8_t* data = sdBuffer;
#if SNES_SD_FUSED_PREFETCH
    bool ready = false;
#endif
    do {
#if SNES_SD_FUSED_PREFETCH
      if (!ready)
#endif
      {
        uint16_t a = address;
        for (uint16_t c = 0; c < 512; ++c, ++a) {
          PORTF = uint8_t(a);
          PORTK = uint8_t(a >> 8);
          NOP; NOP; NOP; NOP; NOP; NOP;
          data[c] = PINC;
        }
      }
      const uint16_t nextAddress = uint16_t(address + 512U);
      if (!state.canAccept512(state.bytes, plan.size)) { ok = false; break; }
      SdFastCrcCandidate candidate{state.raw, 0};
#if SNES_SD_FUSED_PREFETCH
      // Never prefetch across a bank boundary or beyond the file.
      const bool arm = extra && nextAddress != 0 && state.bytes + 512UL < plan.size;
      uint8_t* next = data == sdBuffer ? extra : sdBuffer;
      if (arm) {
        snesSdCandidate = &candidate;
        sd.preparePhysicalWritePrefetch(data, next, nextAddress, sendPrefetchFastSd_SNES, OPTION_SD_FASTCRC_TIGHT);
      }
#endif
      const size_t written = myFile.write(data, 512);
#if SNES_SD_FUSED_PREFETCH
      ready = arm && sd.finishPhysicalWritePrefetch(written);
      snesSdCandidate = nullptr;
#endif
      if (written != 512) { ok = false; break; }
#if SNES_SD_FUSED_PREFETCH
      if (ready) {
        if (OPTION_VERBOSE_PROFILE) ++fused;
      } else {
        if (OPTION_VERBOSE_PROFILE && arm) ++misses;
#else
      {
#endif
        candidate.raw = sdFastCrcSumUpdate512(data, state.raw, candidate.sum);
      }
      state.acceptSector(candidate.raw, candidate.sum);
#if SNES_SD_FUSED_PREFETCH
      if (ready) data = next;
#endif
      // Physical SD: one toggle per 16 KiB, including the bank start above.
      if (nextAddress && !(uint16_t(nextAddress) & 0x3FFFu)) blinkLED();
      address = nextAddress;
    } while (address != 0);
    if (ok) drawSdRomProgress(uint32_t(++processedBanks) * 1024UL, progressTotal);
  }
#if SNES_SD_FUSED_PREFETCH
  const bool enabled = extra != nullptr;
  sd.finishPhysicalWritePrefetch(0);
  PcLink::releaseSdFastPrefetch(extra);
  if (OPTION_VERBOSE_PROFILE) {
    pcPrintSdMetric(F("[SNES SD pipeline] enabled="), enabled);
    pcPrintSdMetric(SD_SHARED_FLASH(fusedBlocks), fused);
    pcPrintSdMetricLine(SD_SHARED_FLASH(misses), misses);
  }
#endif
  return ok;
}

static bool tryFastROM_SNES(SnesSdFastCrcState& state) {
  if (PcLink::usingPcStorage()) return false;
  SnesSdFastRomPlan plan;
  if (!planLinearSdROM_SNES(plan)) {
    PcConsole.println(F("[SNES SD FASTCRC] mode=NORMAL reason=unsupported_layout"));
    return false;
  }

  // Do not fall back after opening/writing a file. Validate a new empty
  // physical destination and the original volume-root directory first.
  setBusInput_SNES();
  createFolder("SNES", "ROM", romName, "sfc");
#if !OPTION_SD_ROM_COMMON_SETUP
  if (!sd.chdir(folder)) fatalSdError();
#endif
  showRomOutputFolder(true);
  if (!openNamedRomOutputFile() || myFile.isPc() ||
      currentFilePosition() != 0 || currentFileLength() != 0)
    print_FatalError(UI_TEXT("SNES FASTCRC invalid output"));

#if OPTION_SD_ROM_WRITE_FAST
  SdRomWriteScope scope;
  beginSdRomWrite(scope, plan.size);
#endif
  state.begin(plan.size);
  sdHostCrcTable(false);
  if (READ_STATE16(romType) == HI || READ_STATE16(romType) == SA) {
    printLineAndRefresh(UI_SHARED(textDumpingHiRom));
  }
  // The fused callback retains the same bank/address order and uses
  // CRC work for the six-NOP minimum settling interval.
#if OPTION_SD_ROM_WRITE_FAST
  const bool wrote = readFastRomBanks_SNES(plan, state, scope.expected != 0);
#else
  const bool wrote = readFastRomBanks_SNES(plan, state, false);
#endif
  const bool complete = state.complete(plan.size);
#if OPTION_SD_ROM_WRITE_FAST
  const bool closed = scope.expected ? scope.finish(myFile, sd) :
                                      state.closeComplete(myFile, plan.size);
#else
  const bool closed = state.closeComplete(myFile, plan.size);
#endif
  if (!wrote || !complete || !closed)
    print_FatalError(UI_TEXT("SNES FASTCRC incomplete/close failed"));
  pcPrintSdMetricLine(F("[SNES SD FASTCRC] mode=FAST readback=0 bytes="), state.bytes);
  return true;
}
#endif

void readROM_SNES() {
  // Set control
  setBusInput_SNES();

  // Get name, add extension and convert to char array for sd lib
  createFolderAndOpenFile("SNES", "ROM", romName, "sfc");
#if OPTION_SD_ROM_WRITE_FAST
  SdRomWriteScope scope;
  SnesSdFastRomPlan plan;
  if (!PcLink::usingPcStorage() && planLinearSdROM_SNES(plan))
    beginSdRomWrite(scope, plan.size);
#endif

  // SA-1 ROM is read linearly from banks C0-FF (64 KiB per bank).
  // The retry callback restores the exact bank/address for each 512-byte
  // chunk, including chunks requested again after a CRC16 failure.
  if (((READ_STATE16(romType) == SA && (romChips == 52 || romChips == 53)) ||
       (READ_STATE16(romType) == HI && romChips != 67 && romChips != 69 &&
        romChips != 85 && romChips != 245 && romChips != 249)) &&
      READ_STATE16(numBanks) > 0 && READ_STATE16(numBanks) <= 64 &&
      myFile.romRetry2M((uint32_t)READ_STATE16(numBanks) * 65536UL,
                       beginC0BankRetry_SNES, readLoRomRetryWord_SNES, true)) {
    closeCurrentFile();
    return;
  }

  // Extended/special LoROM layouts and CX4 can also use the common
  // 512-byte CRC16 retry stream. Keep the exact bank order of the legacy
  // readers and retain CX4's original map-register setup/restore.
  if (READ_STATE16(romType) == LO && READ_STATE16(numBanks) > 0 && READ_STATE16(numBanks) <= 256 &&
      (READ_STATE16(numBanks) > 64 || romChips == 243)) {
    const bool isCx4 = (romChips == 243);
    if (isCx4) {
      prepareCx4Mapping_SNES();
    }

    if (READ_STATE16(numBanks) == 96 &&
        isSplitLoRomChecksum()) {
      loRomRetryLayout = 2;
    } else if (READ_STATE16(romSize) > 24) {
      loRomRetryLayout = 1;
    } else {
      loRomRetryLayout = 0;
    }

    const bool transferred = myFile.romRetry2M(
        (uint32_t)READ_STATE16(numBanks) * 32768UL,
        beginExtendedLoRomRetry_SNES, readLoRomRetryWord_SNES, true, isCx4 || loRomRetryLayout != 0);
    loRomRetryLayout = 0;

    if (isCx4) {
      // Restore the mapping register exactly as the legacy CX4 path does.
      writeCx4Mapping_SNES(cx4Map);
    }
    if (transferred) {
      closeCurrentFile();
      return;
    }
  }

  // Ordinary LoROM only. The full existing path handles unusual bank maps.
  if (READ_STATE16(romType) == LO && romChips <= 2 && READ_STATE16(numBanks) > 0 && READ_STATE16(numBanks) <= 64) {
    loRomRetryLayout = 0;
    if (myFile.romRetry2M((uint32_t)READ_STATE16(numBanks) * 32768UL,
                         beginExtendedLoRomRetry_SNES, readLoRomRetryWord_SNES, true)) {
      closeCurrentFile();
      return;
    }
  }

  //Dump Derby Stallion '96 (Japan) and Sound Novel Tsukuru (Japan) - Actual Size is 24Mb
  if ((READ_STATE16(romType) == LO) && (READ_STATE16(numBanks) == 96) && isSplitLoRomChecksum()) {
    // First 2 MiB: banks 0x00-0x3F; last 1 MiB: banks 0x80-0x9F.
    for (uint8_t bank = 0; bank < 96; bank++) {
      uint8_t currBank = bank < 64 ? bank : bank + 64;
      // Dump the bytes to SD 512B at a time
      for (long currByte = 32768; currByte < 65536; currByte += 512) {
        for (int c = 0; c < 512; c++) {
          sdBuffer[c] = readBank_SNES(currBank, currByte + c);
        }
        writeSdBufferBlock();
      }
    }
  }

  //Dump Low-type ROM
  else if (READ_STATE16(romType) == LO) {
    if (romChips == 243) {                    //0xF3
      prepareCx4Mapping_SNES();
    }
    if (READ_STATE16(romSize) > 24) {
      // ROM > 96 banks (up to 128 banks)
      readLoRomBanks(0x80, READ_STATE16(numBanks) + 0x80, &myFile);
    } else {
      // Read up to 96 banks starting at bank 0×00.
      readLoRomBanks(0, READ_STATE16(numBanks), &myFile);
    }
    if (romChips == 243) {  //0xF3
      // Restore CX4 Mapping Register
      writeCx4Mapping_SNES(cx4Map);
    }
  }

  // S-DD1: restore the selected 1 MiB SOMap page whenever a retry chunk
  // is read, so a frame does not depend on the previously selected page.
  if (READ_STATE16(romType) == HI && (romChips == 67 || romChips == 69) &&
      (READ_STATE16(numBanks) == 64 || READ_STATE16(numBanks) == 96)) {
    controlIn_SNES();
    const byte originalSOMap = readBank_SNES(0, 0x4807);
    sdd1RetryMap = 0xff;
    const bool transferred = myFile.romRetry2M(
        (uint32_t)READ_STATE16(numBanks) * 65536UL,
        beginSdd1Retry_SNES, readLoRomRetryWord_SNES, true, true);
    if (transferred) {
      writeSnesRegister_SNES(0x4807, originalSOMap);
      sdd1RetryMap = originalSOMap;
      closeCurrentFile();
      return;
    }
    sdd1RetryMap = originalSOMap;
  }

  // Dump SDD1 High-type ROM
  else if ((READ_STATE16(romType) == HI) && (romChips == 69 || romChips == 67)) {
    printLineAndRefresh(UI_TEXT("Dumping SDD1 HiRom"));
    controlIn_SNES();
    byte initialSOMap = readBank_SNES(0, 18439);

    for (word currMemmap = 0; currMemmap < (READ_STATE16(numBanks) / 16); currMemmap++) {

      writeSnesRegister_SNES(18439, currMemmap);

      readHiRomBanks(240, 256, &myFile);
      if (currMemmap == 2) display_Clear();  // need more space for the progress bars
    }

    writeSnesRegister_SNES(18439, initialSOMap);
  }

  // SPC7110: rebuild the relevant ROM window mapping from the file offset.
  // 245 exposes 3 MiB (C0-DF + E0-EF); 249 exposes 5 MiB
  // (C0-DF + E0-EF + F0-FF mapped first to page 2, then page 3).
  if (READ_STATE16(romType) == HI &&
      ((romChips == 245 && READ_STATE16(numBanks) == 48) ||
       (romChips == 249 && READ_STATE16(numBanks) == 80))) {
    controlIn_SNES();
    spc7110OriginalDMap = readBank_SNES(0, 0x4831);
    spc7110OriginalEMap = readBank_SNES(0, 0x4832);
    spc7110OriginalFMap = readBank_SNES(0, 0x4833);
    spc7110OriginalSramMap = readBank_SNES(0, 0x4834);
    spc7110RetryMode = 0xff;

    const bool transferred = myFile.romRetry2M(
        (uint32_t)READ_STATE16(numBanks) * 65536UL,
        beginSpc7110Retry_SNES, readLoRomRetryWord_SNES, true, true);
    if (spc7110RetryMode != 0xff) {
      // Restore every mapping register to the value present before dumping.
      restoreSpcPairR63_SNES();
      writeSnesRegister_SNES(0x4833, spc7110OriginalFMap);
      writeSnesRegister_SNES(0x4834, spc7110OriginalSramMap);
    }
    spc7110RetryMode = 0xff;
    if (transferred) {
      closeCurrentFile();
      return;
    }
  }

  // Dump SPC7110 High-type ROM
  else if ((READ_STATE16(romType) == HI) && ((romChips == 245) || (romChips == 249))) {
    printLineAndRefresh(UI_TEXT("Dumping SPC7110 HiRom"));

    // 0xC00000-0xDFFFFF
    //print_Msg(F("Part 1"));
    display_Update();
    readHiRomBanks(192, 224, &myFile);

    if (READ_STATE16(numBanks) > 32) {
      writeSnesRegister_SNES(0x4834, 0xFF);

      // 0xE00000-0xEFFFFF
      //print_Msg(F(" 2"));
      display_Update();
      readHiRomBanks(224, 240, &myFile);

      if (READ_STATE16(numBanks) > 48) {
        // 0xF00000-0xFFFFFF
        //print_Msg(F(" 3"));
        display_Update();
        readHiRomBanks(240, 256, &myFile);

        writeSnesRegister_SNES(0x4833, 3);

        // 0xF00000-0xFFFFFF
        //print_Msg(F(" 4"));
        display_Update();
        readHiRomBanks(240, 256, &myFile);
      }
      //printBlankLine();
      display_Clear();  // need more space due to the 4 progress bars

      // Return mapping registers to initial settings...
      dataOut();
      controlOut_SNES();

      writeBank_SNES(0, 0x4833, 2);
      writeBank_SNES(0, 0x4834, 0);

      setBusInput_SNES();
    }
  }

  // ExHiROM: preserve the legacy C0-FF, then 00-xx physical bank order.
  if (READ_STATE16(romType) == EX && READ_STATE16(numBanks) > 0 && READ_STATE16(numBanks) <= 128 &&
      myFile.romRetry2M((uint32_t)READ_STATE16(numBanks) * 65536UL,
                       beginC0BankRetry_SNES, readLoRomRetryWord_SNES, true, true)) {
    closeCurrentFile();
    return;
  }

  // S-RTC has a split physical layout: C0-FF always contributes the first
  // 4 MiB, then banks 40 onward contribute any remaining ROM banks.
  if (READ_STATE16(romType) == HI && romChips == 85) {
    const uint32_t srtcBanks = (READ_STATE16(numBanks) < 64) ? 64UL : (uint32_t)READ_STATE16(numBanks);
    if (myFile.romRetry2M(srtcBanks * 65536UL,
                          beginSrtcRetry_SNES, readLoRomRetryWord_SNES, true, true)) {
      closeCurrentFile();
      return;
    }
  }

  // Dump standard High-type ROM
  else if ((READ_STATE16(romType) == HI) || (READ_STATE16(romType) == SA) || (READ_STATE16(romType) == EX)) {
    printLineAndRefresh(UI_SHARED(textDumpingHiRom));

    if (romChips == 85) {
      // Daikaijuu Monogatari 2, keeps out S-RTC register area
      readHiRomBanks(192, 192 + 64, &myFile);
      readHiRomBanks(64, READ_STATE16(numBanks), &myFile);  // (64 + (numBanks - 64))
    } else {
      readHiRomBanks(192, READ_STATE16(numBanks) + 192, &myFile);
    }
  }

  // Close the file:
#if OPTION_SD_ROM_WRITE_FAST
  finishSdRomWrite(scope);
#else
  closeCurrentFile();
#endif
}

/******************************************
  SNES SRAM Functions
*****************************************/
// Write file to SRAM
static void writeSramRange_SNES(byte bank, long start, long end, bool fromFile, byte value) __attribute__((noinline));
static void writeSramRange_SNES(byte bank, long start, long end, bool fromFile, byte value) {
  for (long address = start; address < end; ++address) {
    writeBank_SNES(bank, address, fromFile ? readCurrentFileByte() : value);
  }
}

void writeSramFileRange_SNES(byte bank, long start, long end, byte) {
  writeSramRange_SNES(bank, start, end, true, 0);
}

void readSramFileRange_SNES(byte bank, long start, long end, byte) {
  for (long address = start; address < end; ++address) {
    myFile.write(readBank_SNES(bank, address));
  }
}

void visitSramBanks_SNES(byte bank, long start, long capacity, long size,
                         void (*visit)(byte, long, long, byte), byte value) {
  if (size <= capacity) {
    visit(bank, start, start + size, value);
    return;
  }
  // Preserve the original whole-bank count for large SRAM.
  while (size >= capacity) {
    visit(bank++, start, start + capacity, value);
    size -= capacity;
  }
}

// Change the SPC7110 SRAM register and restore the data bus to input.
static void setSpc7110SramAccess_SNES(byte value) __attribute__((noinline));
static void setSpc7110SramAccess_SNES(byte value) {
  dataOut();
  writeBank_SNES(0, 0x4830, value);
  dataIn();
}

// Shared SRAM mapping. Write callers already have the data bus set to output.
// SA1 writes use their separate BW-RAM bank setup.
static void visitSramMapping_SNES(void (*visit)(byte, long, long, byte), byte value, bool writing) __attribute__((noinline));
static void visitSramMapping_SNES(void (*visit)(byte, long, long, byte), byte value, bool writing) {
  if (READ_STATE16(romType) == LO) {
    // Sram size
    long lastByte = (long(READ_STATE32(sramSize)) * 128);
    if ((romChips == 19) || (romChips == 20) || (romChips == 21) || (romChips == 26)) {  // SuperFX
      visitSramBanks_SNES(0x70, 0x0000, 0x10000L, lastByte, visit, value);
    } else visitSramBanks_SNES(0x70, 0x0000, 0x8000L, lastByte, visit, value);
  } else if (READ_STATE16(romType) == HI && (romChips == 245 || romChips == 249)) {
    // Configure SPC7110 SRAM Register.
    if (writing) writeBank_SNES(0, 0x4830, 0x80);
    else setSpc7110SramAccess_SNES(0x80);
    long lastByte = (long(READ_STATE32(sramSize)) * 128) + 0x6000;
    visit(0x30, 0x6000, lastByte, value);
    setSpc7110SramAccess_SNES(0);
  } else if (READ_STATE16(romType) == HI || READ_STATE16(romType) == EX || (READ_STATE16(romType) == SA && !writing)) {
    // All three mappings require CS(PH3) high.
    PORTH |= (1 << 3);
    long lastByte = (long(READ_STATE32(sramSize)) * 128);
    if (READ_STATE16(romType) == SA)
      visitSramBanks_SNES(0x40, 0, 0x10000L, lastByte, visit, value);
    else
      visitSramBanks_SNES(READ_STATE16(romType) == EX ? 0xB0 : 0x30, 0x6000, 0x2000L, lastByte, visit, value);
  }
}

static void writeSa1SramBlocks_SNES(bool fromFile, byte value) __attribute__((noinline));
static void enableSa1BlockZeroP16_SNES() __attribute__((noinline));
static void enableSa1BlockZeroP16_SNES() {
  writeBank_SNES(0, 0x2224, 0);
  writeBank_SNES(0, 0x2226, 0x80);
}

static void writeSa1SramBlocks_SNES(bool fromFile, byte value) {
  // SRAM size is in Kbits; the 0x2000-byte block count is size/64.
  const byte lastBlock = byte(READ_STATE32(sramSize) >> 6);
  if (i2c_found) {
    // Enable CPU Clock
    clockgen.output_enable(SI5351_CLK1, 1);
    if (fromFile) clockgen.update_status();
  }

  // Direct writes to BW-RAM (SRAM) in banks 0x40-0x43 don't work
  // Break BW-RAM (SRAM) into 0x2000 blocks

  // Writing SRAM on SA1 needs CS(PH3) to be high
  // PORTH |=  (1 << 3);

  // Setup BW-RAM
  // Set 0x2224 (SNES BMAPS) to map SRAM Block 0 to 0x6000-0x7FFF
  enableSa1BlockZeroP16_SNES();
  // Set 0x2228 (SNES BWPA) to 0x00 BW-RAM Write-Protected Area
  writeBank_SNES(0, 0x2228, 0);
  fixedDelayMs<1000>();

  // Use $2224 (SNES) to map BW-RAM block to 0x6000-0x7FFF
  // Use $2226 (SNES) to write enable the BW-RAM
  for (byte currBlock = 0; currBlock < lastBlock; currBlock++) {
    // Set 0x2224 (SNES BMAPS) to map SRAM Block to 0x6000-0x7FFF
    writeBank_SNES(0, 0x2224, currBlock);
    // Set 0x2226 (SNES SBWE) to 0x80 Write Enable
    writeBank_SNES(0, 0x2226, 0x80);
    for (long currByte = 0x6000; currByte < 0x8000; currByte += 512) {
      if (fromFile) readSdBufferBlock();
      for (int c = 0; c < 512; c++) {
        writeBank_SNES(0, currByte + c, fromFile ? sdBuffer[c] : value);
      }
    }
  }
}

void writeSRAM(boolean browseFile) {
  if (browseFile) {
    browseRootFileWithPathAndClear(FS(SharedFlashText::textSelectSrmFile));
  } else
    strcpy(filePath, fileName);

  //open file on sd card
  if (openSelectedOrReportMissing()) {

    // Set pins to output
    dataOut();

    // Set RST RD WR to High and CS to Low
    controlOut_SNES();

    // LoRom
    visitSramMapping_SNES(writeSramFileRange_SNES, 0, true);
    // SA1
    if (READ_STATE16(romType) == SA) {
      writeSa1SramBlocks_SNES(true, 0);
      // Rewrite first 16 bytes since they often get written incorrectly(fixes Super Bomberman Panic Bomber W), first byte needs to be written last(fixes PGA Tour 96)
      rewindCurrentFile();
      readIntoSdBuffer(16);
      enableSa1BlockZeroP16_SNES();
      for (int c = 15; c >= 0; c--) {
        writeBank_SNES(0, 0x6000 + c,  sdBuffer[c]);
      }
      if (i2c_found) {
        // Disable CPU clock
        clockgen.output_enable(SI5351_CLK1, 0);
      }
    }

    // Set pins to input
    dataIn();

    // Close the file:
    closeAndShowSramWritten();

  }
}

void readSRAM() {
  const uint32_t startedAt = PcLink::hostTime();
  // set control
  controlIn_SNES();

  // Get name, add extension and convert to char array for sd lib
  createDbSaveFolder("SNES", "srm");

  //open file on sd card
  if (!openNamedOutputFile()) {
    fatalSdError();
  }
  visitSramMapping_SNES(readSramFileRange_SNES, 0, false);

  // Close the file:
  closeCurrentFile();

  // Signal end of process
  display_Clear();
  showDbSaveFolder(FS(SharedFlashText::textSavedTo));
  finishDbSaveLog(startedAt);
}

// Check if the SRAM was written without any error
static void verifySramRange_SNES(byte bank, long start, long end, bool fromFile, byte value) __attribute__((noinline));
static void verifySramRange_SNES(byte bank, long start, long end, bool fromFile, byte value) {
  for (long address = start; address < end; address += 512) {
    if (fromFile) readSdBufferBlock();
    for (int c = 0; c < 512; ++c) {
      byte expected = fromFile ? sdBuffer[c] : value;
      if (readBank_SNES(bank, address + c) != expected) countVerifyMismatch(writeErrors);
    }
  }
}

void verifySramFileRange_SNES(byte bank, long start, long end, byte) {
  verifySramRange_SNES(bank, start, end, true, 0);
}

void verifySramFillRange_SNES(byte bank, long start, long end, byte value) {
  verifySramRange_SNES(bank, start, end, false, value);
}

void fillSramRange_SNES(byte bank, long start, long end, byte value) {
  writeSramRange_SNES(bank, start, end, false, value);
}

unsigned long verifySRAM() {
  //open file on sd card
  if (openSelectedFileForRead()) {

    // Variable for errors
    resetVerifyCount(writeErrors);

    // Set control
    controlIn_SNES();

    visitSramMapping_SNES(verifySramFileRange_SNES, 0, false);
    if (READ_STATE16(romType) == SA) {
      // Reset SA1
      // Set pins to input
      dataIn();
      // Close the file:
      closeCurrentFile();
      if (READ_STATE32(writeErrors) == 0) {
        println_Msg(UI_SHARED(textVerifiedOK));
      } else {
        showVerificationErrorCount(READ_STATE32(writeErrors));
      }
      updateDisplayAndWait();

      stopSnesClocks_resetCic_resetCart();

      showResettingAndUpdate();
      fixedDelayMs<3000>();  // wait 3 secs
      resetArduino();
    }
    // Close the file:
    closeCurrentFile();
    return READ_STATE32(writeErrors);
  } else {
    print_Error(open_file_STR);
    return 1;
  }
}

// Overwrite the entire SRAM
boolean eraseSRAM(byte b) {
  print_Msg(F("0x"));
  print_Msg(b, HEX);
  printAndRefresh(F(": "));

  // Set pins to output
  dataOut();

  // Set control pins
  controlOut_SNES();

  visitSramMapping_SNES(fillSramRange_SNES, b, true);
  // SA1
  if (READ_STATE16(romType) == SA) {
    writeSa1SramBlocks_SNES(false, b);
    // Rewrite First Byte
    enableSa1BlockZeroP16_SNES();
    writeBank_SNES(0, 0x6000, b);

    if (i2c_found) {
      // Disable CPU clock
      clockgen.output_enable(SI5351_CLK1, 0);
    }
  }

  dataIn();

  // Variable for errors
  resetVerifyCount(writeErrors);

  // Set control
  controlIn_SNES();

  visitSramMapping_SNES(verifySramFillRange_SNES, b, false);
  if (READ_STATE32(writeErrors) == 0) {
    printOkLine();
    return 1;
  } else {
    println_Msg(FS(SharedFlashText::textERROR));
    return 0;
  }
  display_Update();
}

#endif

//******************************************
// End of File
//******************************************
