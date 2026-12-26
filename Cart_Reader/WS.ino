//*********************************************************
// BANDAI WONDERSWAN & BENESSE POCKET CHALLENGE V2 MODULE
//*********************************************************
#ifdef ENABLE_WS
#if OPTION_WS_ROM_FAST
#include "PceWsRomFast.h"
#if OPTION_PCE_WS_PC_2M
#include "WsPcRom.h"
#endif
#endif
// Cartridge pinout
// 48P 1.25mm pitch connector
// C1, C48     : GND
// C24, C25    : VDD (+3.3v)
// C16-C23     : D7-D0
// C34-C39     : D8-D13
// C14-C15     : D15-D14
// C26-C29     : A(-1)-A2
// C10-C13     : A6-A3
// C30-C33     : A18-A15
// C2,C3,C4,C5 : A14,A9,A10,A8
// C6,C7,C8,C9 : A7,A12,A13,A11
// C40         : /RST
// C41         : /IO? (only use when unlocking MMC)
// C42         : /MMC (access port on cartridge with both /CART and /MMC = L)
// C43         : /OE
// C44         : /WE
// C45         : /CART? (L when accessing cartridge (ROM/SRAM/PORT))
// C46         : INT (for RTC alarm interrupt)
// C47         : CLK (384KHz on WS)

#ifdef OPTION_WS_ADAPTER_V2
#define WS_CLK_BIT 5  // USE PE5 as CLK
#else
#define WS_CLK_BIT 3  // USE PE3 as CLK
#endif

/******************************************
  Menu
*****************************************/
static const char wsMenuItem5[] PROGMEM = "Write WitchOS";
static const char *const menuOptionsWS[] PROGMEM = { FSTRING_READ_ROM, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, FSTRING_RESET, wsMenuItem5 };
static const uint8_t wwLaunchCode[] PROGMEM = { 0xea, 0x00, 0x00, 0x00, 0xe0, 0x00, 0xff, 0xff };
static uint8_t wsGameOrientation = 0;
static uint8_t wsGameHasRTC = 0;
static uint16_t wsGameChecksum = 0;
static uint8_t wsEepromShiftReg[2];
static boolean wsWitch = false;
static uint16_t readROM_WS(char* outPathBuf, size_t bufferSize, uint32_t& rawCrc, bool& supplied);
static boolean compareChecksum_WS(uint16_t checksum, uint32_t rawCrc, bool supplied);

bool setup_WS() {
  // Request 3.3V
  setVoltage(VOLTS_SET_3V3);

  // A-1 - A6
  DDRF = 0xff;
  // A7 - A14
  DDRK = 0xff;
  // A15 - A22
  DDRL = 0xff;

  // D0 - D15
  DDRC = 0x00;
  DDRA = 0x00;

  // controls
  DDRH |= ((1 << 0) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6));
  PORTH |= ((1 << 0) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6));

  // CLK outputs LOW
  DDRE |= (1 << WS_CLK_BIT);
  PORTE &= ~(1 << WS_CLK_BIT);

  // IO? as input with internal pull-up enabled
  DDRE &= ~(1 << 4);
  PORTE |= (1 << 4);

  // INT as input with internal pull-up enabled
  DDRG &= ~(1 << 5);
  PORTG |= (1 << 5);

  // unlock MMC
  //  if (!unlockMMC2003_WS())
  //    print_FatalError(F("Can't initial MMC"));

  //  if (getCartInfo_WS() != 0xea)
  //    print_FatalError(F("Rom header read error"));

  printLineAndRefresh(UI_SHARED(textInitializing));

  const bool bounded = standaloneCandidate(9) || PcLink::connected();
  const unsigned long started = millis();
  do {
    unlockMMC2003_WS();
    if (headerCheck())
      break;
    if (bounded && millis() - started >= 2000) {
      print_Error(UI_TEXT("Cartridge Error: WS header unreadable"));
      return false;
    }
  } while (true);

  getCartInfo_WS();

  showCartInfo_WS();
  return true;
}

static boolean headerCheck() {
  dataIn_WS();

  for (uint32_t i = 0; i < 16; i += 2)
    * ((uint16_t *)(sdBuffer + i)) = readWord_WS(0xffff0 + i);

  uint8_t startByte = sdBuffer[0];
  if (startByte == 0xEA) {  // Start should be 0xEA
    uint8_t zeroByte = sdBuffer[5];
    if (zeroByte == 0) {  // Zero Byte
      uint8_t systemByte = sdBuffer[7];
      if (systemByte < 2) {  // System < 2
        uint8_t revisionByte = sdBuffer[9];
        if ((revisionByte < 7) || (revisionByte == 0x80)) {  // Known Revisions: 0 to 6 and 0x80
          uint8_t sizeByte = sdBuffer[10];
          if (sizeByte < 10)  // Rom Size < 10
            return true;
        }
      }
    }
  }
  return false;
}

void wsMenu() {
  uint8_t mainMenu = (wsWitch ? 5 : 4);

  convertPgm(menuOptionsWS, mainMenu);
  mainMenu = chooseMenuOption(FS(SharedFlashText::textWSMenu), mainMenu);

  if (mainMenu <= 2) changeToStorageRoot();
  switch (mainMenu) {
    case 0:
      {
        // Read Rom
#if OPTION_WS_ROM_FAST
        sdHostBegin(1);
#endif
        uint32_t rawCrc = 0;
        bool supplied = false;
        const uint16_t checksum = readROM_WS(filePath, FILEPATH_LENGTH, rawCrc, supplied);
        compareChecksum_WS(checksum, rawCrc, supplied);
#if OPTION_WS_ROM_FAST
        sdHostFinish();
#endif
        changeToStorageRoot();
        break;
      }
    case 1:
    case 2:
      {
        const bool writing = mainMenu == 2;
        switch (saveType) {
          case 0: println_Msg(UI_SHARED(textNoSaveForThisGame)); break;
          case 1:
            if (writing) {
              writeSRAM_WS();
              verifySRAM_WS();
            } else readSRAM_WS();
            break;
          case 2:
            if (writing) {
              writeEEPROM_WS();
              verifyEEPROM_WS();
            } else readEEPROM_WS();
            break;
          default: println_Msg(UI_SHARED(textUnknownSaveType)); break;
        }
        break;
      }
    case 4:
      {
        writeWitchOS_WS();
        break;
      }
    default:
      {
        // reset
        resetArduino();
        break;
      }
  }

  blankLineAndWaitForButton();
}

static void unlockWordFlash_WS() __attribute__((noinline));
static void unlockWordFlash_WS() {
  writeWord_WS(0x80aaa, 0xaaaa);
  writeWord_WS(0x80555, 0x5555);
}

static void driveAndUnlockFlash_WS() __attribute__((noinline));
static void driveAndUnlockFlash_WS() {
  dataOut_WS();
  unlockWordFlash_WS();
}

static bool hasServiceSignature_WS(uint32_t address) {
  return readWord_WS(address) == 0x006c && readWord_WS(address + 2) == 0x5b1b;
}

static uint8_t getCartInfo_WS() {
  dataIn_WS();

  //  for (uint32_t i = 0; i < 16; i += 2)
  //    *((uint16_t*)(sdBuffer + i)) = readWord_WS(0xffff0 + i);

  wsGameChecksum = *(uint16_t *)(sdBuffer + 14);
  wsWitch = false;

  // some game has wrong info in header
  // patch here
  // Header overrides: first three checksums set SRAM size, remaining five set COLOR.
  static const uint16_t headerOverridesR103[] PROGMEM = {
    0xe600, 0x8eed, 0xee90, 0x26db, 0xbfdf, 0x50ca, 0x9238, 0x04F1
  };
  for (byte i = 0; i < sizeof(headerOverridesR103) / sizeof(headerOverridesR103[0]); ++i) {
    if (wsGameChecksum == pgm_read_word(&headerOverridesR103[i])) {
      if (i < 3)
        sdBuffer[11] = 0x02;
      else
        sdBuffer[7] |= 0x01;
      break;
    }
  }
  switch (wsGameChecksum) {
    case 0x7f73:  // BAN030
      {
        // missing developerId and cartId
        sdBuffer[6] = 0x01;
        sdBuffer[8] = 0x30;
        break;
      }
    case 0xeafd:  //BANC33
      {
        // enable GPIO and set to LOW
        dataOut_WS();
        writeByte_WSPort(0xcc, 0x03);
        writeByte_WSPort(0xcd, 0x00);
        break;
      }
    case 0x0000:
      {
        // developerId/cartId/checksum are all filled with 0x00 in witch based games
        dataIn_WS();
        if (readWord_WS(0xf0000) == 0x4c45 && readWord_WS(0xf0002) == 0x5349 && readWord_WS(0xf0004) == 0x0041) {
          // check witch BIOS
          if (hasServiceSignature_WS(0xfff5e)) {
            // check flashchip
            // should be a MBM29DL400TC
            driveAndUnlockFlash_WS();
            writeWord_WS(0x80aaa, 0x9090);

            dataIn_WS();
            if (readWord_WS(0x80000) == 0x0004 && readWord_WS(0x80002) == 0x220c)
              wsWitch = true;

            dataOut_WS();
            writeWord_WS(0x80000, 0xf0f0);
            dataIn_WS();

            // 7AC003
            sdBuffer[6] = 0x7a;
            sdBuffer[8] = 0x03;
          }
          // check service menu
          else if (hasServiceSignature_WS(0xfff22)) {
            if (readWord_WS(0x93246) == 0x4a2f && readWord_WS(0x93248) == 0x5353 && readWord_WS(0x9324a) == 0x2e32) {
              // jss2
              sdBuffer[6] = 0xff;   // WWGP
              sdBuffer[8] = 0x1a;   // 2001A
              sdBuffer[7] = 0x01;   // color only
              sdBuffer[10] = 0x04;  // size based on ROM chip capacity

              if (readWord_WS(0x93e9c) == 0x4648 && readWord_WS(0x93e9e) == 0x0050) {
                // WWGP2001A3 -> HFP Version
                sdBuffer[9] = 0x03;
                wsGameChecksum = 0x4870;
              } else {
                // TODO check other jss2 version
              }
            } else if (readWord_WS(0xe4260) == 0x6b64 && readWord_WS(0xe4262) == 0x696e) {
              // dknight
              sdBuffer[6] = 0xff;  // WWGP
              sdBuffer[8] = 0x2b;  // 2002B
              sdBuffer[7] = 0x01;  // color only
              sdBuffer[9] = 0x00;
              sdBuffer[10] = 0x04;  // size based on ROM chip (MR27V1602) capacity
              wsGameChecksum = 0x8b1c;
            }
          }
        } else if (sdBuffer[6] == 0x2a && sdBuffer[8] == 0x01 && sdBuffer[9] == 0x01) {
          // Mobile WonderGate v1.1, checksum is filled with 0x0000
          wsGameChecksum = 0x1da0;
        }

        break;
      }
  }

  romType = (sdBuffer[7] & 0x01);  // wsc only = 1
  romVersion = sdBuffer[9];
  romSize = sdBuffer[10];
  WRITE_STATE32(sramSize, sdBuffer[11]);
  wsGameOrientation = (sdBuffer[12] & 0x01);
  wsGameHasRTC = (sdBuffer[13] & 0x01);

  getDeveloperName_WS(sdBuffer[6]);
  cartID[0] = romType ? 'C' : '0';
  formatByteHex(cartID + 1, sdBuffer[8]);
  formatWordHex(checksumStr, wsGameChecksum);
  // The decoder emits at most four vendor characters; cartID has three plus NUL.
  char* nameEnd = romName;
  const char* vendor = vendorID;
  while (*vendor)
    *nameEnd++ = *vendor++;
  memcpy(nameEnd, cartID, 4);

  static const uint8_t romSizeUnits[] PROGMEM = { 0, 2, 4, 8, 16, 0, 32, 0, 64, 128 };
  WRITE_STATE32(cartSize, romSize < sizeof(romSizeUnits) ? (uint32_t)pgm_read_byte(&romSizeUnits[romSize]) * 131072UL : 0);

  static const uint8_t sramSizesIn64s[] PROGMEM = { 0, 1, 4, 16, 32, 64 };
  if (READ_STATE32(sramSize) <= 5) {
    saveType = READ_STATE32(sramSize) != 0;
    WRITE_STATE32(sramSize, uint16_t(pgm_read_byte(&sramSizesIn64s[READ_STATE32(sramSize)])) << 6);
  } else if (READ_STATE32(sramSize) == 0x10 || READ_STATE32(sramSize) == 0x20 || READ_STATE32(sramSize) == 0x50) {
    saveType = 2;
    WRITE_STATE32(sramSize, READ_STATE32(sramSize) == 0x10 ? 1 : (READ_STATE32(sramSize) == 0x20 ? 16 : 8));
  } else {
    saveType = 0xff;
  }

  if (saveType == 2)
    unprotectEEPROM_WS();

  // should be 0xea (JMPF instruction)
  return sdBuffer[0];
}

static void showCartInfo_WS() {
  display_Clear();

  println_Msg(UI_SHARED(textCartInfo));

  print_Msg(UI_SHARED(textGame));
  println_Msg(romName);

  printRomSizeLabel();
  if (READ_STATE32(cartSize) == 0x00)
    println_Msg(romSize, HEX);
  else {
    print_Msg((READ_STATE32(cartSize) >> 17));
    println_Msg(F(" Mb"));
  }

  print_Msg(UI_TEXT("Save: "));
  switch (saveType) {
    case 0: println_Msg(UI_SHARED(textNone)); break;
    case 1:
    case 2:
      print_Msg(saveType == 1 ? F("Sram ") : F("Eeprom "));
      print_Msg(READ_STATE32(sramSize));
      println_Msg(F(" Kb"));
      break;
    default: println_Msg(READ_STATE32(sramSize), HEX); break;
  }

  print_Msg(UI_SHARED(textVersion1));
  println_Msg(romVersion, HEX);

  print_Msg(FS(FSTRING_CHECKSUM));
  println_Msg(checksumStr);

  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
}

static constexpr uint16_t packDeveloper_WS(char a, char b, char c);
static constexpr uint16_t packDeveloper_WS(char a, char b, char c) {
  return uint16_t(a - 'A' + 1) | (uint16_t(b - 'A' + 1) << 5) | (uint16_t(c - 'A' + 1) << 10);
}

static void getDeveloperName_WS(uint8_t id) {

  static const uint16_t names[] PROGMEM = {
    packDeveloper_WS('B', 'A', 'N'), packDeveloper_WS('T', 'A', 'T'), packDeveloper_WS('T', 'M', 'Y'),
    packDeveloper_WS('K', 'E', 'X'), packDeveloper_WS('D', 'T', 'E'), packDeveloper_WS('A', 'A', 'E'),
    packDeveloper_WS('M', 'D', 'E'), packDeveloper_WS('N', 'H', 'B'), 0,
    packDeveloper_WS('C', 'C', 'J'), packDeveloper_WS('S', 'U', 'M'), packDeveloper_WS('S', 'U', 'N'),
    packDeveloper_WS('P', 'A', 'W'), packDeveloper_WS('B', 'P', 'R'), 0,
    packDeveloper_WS('J', 'L', 'C'), packDeveloper_WS('M', 'G', 'A'), packDeveloper_WS('K', 'N', 'M'),
    0, 0, 0,
    packDeveloper_WS('K', 'B', 'S'), packDeveloper_WS('B', 'T', 'M'), packDeveloper_WS('K', 'G', 'T'),
    packDeveloper_WS('S', 'R', 'V'), packDeveloper_WS('C', 'F', 'T'), packDeveloper_WS('M', 'G', 'H'),
    0, packDeveloper_WS('B', 'E', 'C'), packDeveloper_WS('N', 'A', 'P'),
    packDeveloper_WS('B', 'V', 'L'), packDeveloper_WS('A', 'T', 'N'), packDeveloper_WS('K', 'D', 'X'),
    packDeveloper_WS('H', 'A', 'L'), packDeveloper_WS('Y', 'K', 'E'), packDeveloper_WS('O', 'M', 'M'),
    packDeveloper_WS('L', 'A', 'Y'), packDeveloper_WS('K', 'D', 'K'), packDeveloper_WS('S', 'H', 'L'),
    packDeveloper_WS('S', 'Q', 'R'), 0, packDeveloper_WS('S', 'C', 'C'),
    packDeveloper_WS('T', 'M', 'C'), 0, packDeveloper_WS('N', 'M', 'C'),
    packDeveloper_WS('S', 'E', 'S'), packDeveloper_WS('H', 'T', 'R'), 0,
    packDeveloper_WS('V', 'G', 'D'), 0, packDeveloper_WS('W', 'I', 'Z'),
    0, 0, packDeveloper_WS('C', 'P', 'C'),
  };
  if (id >= 1 && id <= 0x36) {
    uint16_t name = pgm_read_word(&names[id - 1]);
    if (name) {
      for (uint8_t i = 0; i < 3; ++i) {
        vendorID[i] = 'A' - 1 + (name & 31);
        name >>= 5;
      }
      vendorID[3] = '\0';
      return;
    }
  } else if (id == 0x7A || id == 0xFF) {
    strcpy_P(vendorID, id == 0x7A ? PSTR("7AC") : PSTR("WWGP"));
    return;
  }
  formatByteHex(vendorID, id);
}

#if OPTION_WS_ROM_FAST
// The ROM window is always segment 2, with a 64 KiB mapper bank.
// Keep the original CART/OE strobe and all three access NOPs.
#if OPTION_PCE_WS_PC_2M
// Eliminate the per-word helper call without changing the bus interval.
static inline void readRomWordFast_WS(uint8_t low, uint8_t* out) __attribute__((always_inline));
#endif
static inline void readRomWordFast_WS(uint8_t low, uint8_t* out) {
  PORTF = low;
  PORTH &= ~((1 << 3) | (1 << 6));
  NOP;
  NOP;
  NOP;
  const uint8_t hi = PINA;
  const uint8_t lo = PINC;
  PORTH |= (1 << 3) | (1 << 6);
  out[0] = lo;
  out[1] = hi;
}

static void readFastRomBlock_WS(uint16_t address, uint8_t* out) {
  PORTL = 2;
  uint8_t high = uint8_t(address >> 8);
  for (uint8_t page = 0; page < 2; ++page) {
    PORTK = high++;
    uint8_t low = 0;
    do {
      readRomWordFast_WS(low, out);
      out += 2;
      low += 2;
    } while (low);
  }
}

#if OPTION_PCE_WS_PC_2M
// The raw retry protocol owns UART0 and its private CRPC buffer. Borrow the
// otherwise idle SD sector buffer for 128 replacement sums, then return it
// before ordinary file/console work. No extra heap or permanent sum table.
static WsPcRomChecksum wsPcChecksum;
static uint16_t wsPcBank = 256;
static uint8_t wsPcLow;

static void beginWsPcRetryBlock(uint32_t offset) {
  wsPcChecksum.begin(offset, READ_STATE32(cartSize), wsWitch);
  const uint8_t bank = wsPcRomBankForOffset(READ_STATE32(cartSize), offset);
  if (wsPcBank != bank) {
    dataOut_WS();
    writeByte_WSPort(0xc2, bank);
    if (wsGameChecksum == 0xeafd) writeByte_WSPort(0xcd, bank & 3);
    dataIn_WS();
    wsPcBank = bank;
  }
  // Every frame starts from its absolute file offset, including selective
  // retries that move backwards across a mapper or 256-byte page boundary.
  PORTL = 2;
  PORTK = uint8_t(offset >> 8);
  wsPcLow = uint8_t(offset);
}

static void readWsPcRetryWord(uint8_t* output) {
  readRomWordFast_WS(wsPcLow, output);
  wsPcLow += 2;
  if (!wsPcLow) ++PORTK;
  wsPcChecksum.addWord(output[0], output[1]);
}

static void wsPcRetryRoundStarted(uint8_t round) {
  wsPcChecksum.roundStarted(round);
}

static void wsPcRetryProgress(uint32_t) {
  // The host reports raw-transfer progress. Avoid CRPC messages or panel
  // flushes while UART0 is carrying retry frames and acknowledgements.
  blinkLEDLocal();
}
#endif

#if SD_OTHER_PREFETCH_ENABLED
#if OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT
static void sendRomSector_WS(const uint8_t* src, uint8_t* dst, uint32_t address,
                             SdFastCrcCandidate& candidate) {
  PORTL = 2;
#if OPTION_SD_FASTCRC_RAM_ALL
  if (const uint32_t* table = PcLink::sdFastPrefetchRamTable()) {
    candidate.raw = wsSdFastCrcRamSend512(src, dst, uint16_t(address),
        candidate.raw, table, &candidate.sum);
    return;
  }
#endif
  candidate.raw = wsSdFastCrcSend512(src, dst, uint16_t(address),
      candidate.raw, PcLink::crc32FlashTable(), &candidate.sum);
}
// WonderWitch's earlier banks are included in CRC32 but not the internal
// checksum. The final stored checksum is still subtracted by the caller.
static void sendRomSectorNoSum_WS(const uint8_t* src, uint8_t* dst, uint32_t address,
                                  SdFastCrcCandidate& candidate) {
  sendRomSector_WS(src, dst, address, candidate);
  candidate.sum = 0;
}
#else
static void readRomPair_WS(uint32_t address, uint8_t* out) {
  PORTL = 2;
  PORTK = uint8_t(address >> 8);
  readRomWordFast_WS(uint8_t(address), out);
}
#endif
#endif
#endif

static void finishRomLed_WS() {
  if (wsGameChecksum == 0xeafd) {
    dataOut_WS();
    writeByte_WSPort(0xcd, 0x00);
  }
}

static uint16_t readROM_WS(char *outPathBuf, size_t bufferSize, uint32_t& rawCrc, bool& supplied) {
  rawCrc = 0;
  supplied = false;
#if OPTION_WS_ROM_FAST
  createFolder("WS", "ROM", romName, (romType & 1) ? "wsc" : "ws");
#else
  // generate fullname of rom file
  formatText_P(fileName, FILENAME_LENGTH, PSTR("%s.ws%c"), romName, ((romType & 1) ? 'c' : '\0'));

  // create a new folder for storing rom file
  loadDumpFolderNumber();
  formatRomFolder(PSTR("WS/ROM/%s/%d"), foldern);
  enterDumpFolder();
#endif

  // filling output file path to buffer
  if (outPathBuf != NULL && bufferSize > 0)
    formatTextPair(outPathBuf, bufferSize, PSTR("%s/%s"), folder, fileName);

#if OPTION_WS_ROM_FAST
  showRomOutputFolder(true);
  if (!openNamedRomOutputFile())
    fatalCreateFileError();
#if OPTION_PCE_WS_PC_2M
  const bool pcRetry = PcLink::usingPcStorage() && myFile.isPc()
                       && wsPcRomSizeSupported(READ_STATE32(cartSize));
  if (pcRetry) {
    static_assert(sizeof(sdBuffer) >= WsPcRomChecksum::storageBytes,
                  "WS retry sums fit the idle sector buffer");
    startProgressBar(READ_STATE32(cartSize));
    wsPcChecksum.reset(sdBuffer);
    wsPcBank = 256;
    const bool transferred = myFile.romRetry2M(
        READ_STATE32(cartSize), beginWsPcRetryBlock, readWsPcRetryWord,
        PcLink::RETRY_PROFILE_WS, wsPcRetryRoundStarted, false, wsPcRetryProgress);
    wsPcChecksum.finish();
    if (transferred) {
      const uint16_t checksum = wsPcChecksum.value();
      draw_progressbar(READ_STATE32(cartSize), READ_STATE32(cartSize));
      closeCurrentFile();
      finishRomLed_WS();
      return checksum;
    }
    // An explicit pre-payload refusal leaves the file empty. The ordinary
    // ROM path below restores every bank and owns sdBuffer again.
  }
#endif
#if OPTION_SD_ROM_WRITE_FAST || OPTION_SD_OTHER_FASTCRC
  SdRomWriteScope scope;
#endif
#if OPTION_SD_OTHER_FASTCRC
  SdRomFastStream stream;
  uint16_t excludedSum = 0;
#endif
#if OPTION_SD_OTHER_FASTCRC
  beginSdFastStream(stream, READ_STATE32(cartSize));
#endif
#if OPTION_SD_ROM_WRITE_FAST
  beginSdRomWrite(scope, READ_STATE32(cartSize));
#endif
#if SD_OTHER_PREFETCH_ENABLED
  SdRomPairPipeline pipeline;
  beginSdOtherPrefetch(pipeline, stream, scope,
      OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT && OPTION_SD_FASTCRC_RAM_ALL,
      OPTION_SD_FASTCRC_BORROW_PC_BUFFER);
#endif
#if OPTION_SD_ROM_WRITE_FAST
  reportPceWsSdMode(scope,
#if SD_OTHER_PREFETCH_ENABLED
                    pipeline.extra != nullptr
#else
                    false
#endif
                    );
#endif
#else
  printAndIncrementFolder(true);
  requireOutputOrCreateError();
#endif

  // get correct starting rom bank
  uint16_t bank = (256 - (READ_STATE32(cartSize) >> 16));
  uint32_t progress = 0;
  uint16_t checksum = 0;

#if OPTION_WS_ROM_FAST && OPTION_PCE_WS_PC_2M
  if (!pcRetry)
#endif
    startProgressBar(READ_STATE32(cartSize));

  // start reading rom
  for (; bank <= 0xff; bank++) {
    // switch bank on segment 0x2
    dataOut_WS();
    writeByte_WSPort(0xc2, bank);

    // blink LED on cartridge (only for BANC33)
    if (wsGameChecksum == 0xeafd)
      writeByte_WSPort(0xcd, (bank & 0x03));

    dataIn_WS();
#if OPTION_WS_ROM_FAST && SD_OTHER_PREFETCH_ENABLED
    pipeline.resetBank(sdBuffer);
#endif
    for (uint32_t addr = 0; addr < 0x10000; addr += 512) {
      // blink LED
      if ((addr & ((1 << 14) - 1)) == 0)
        blinkLED();

#if OPTION_WS_ROM_FAST
      uint8_t* block = sdBuffer;
#if SD_OTHER_PREFETCH_ENABLED
      if (pipeline.extra) {
        block = pipeline.data;
        if (!pipeline.ready) readFastRomBlock_WS(uint16_t(addr), block);
      } else
#endif
        readFastRomBlock_WS(uint16_t(addr), block);

      const uint16_t count = wsRomChecksumCount(wsWitch, bank, progress, READ_STATE32(cartSize));
#if OPTION_SD_OTHER_FASTCRC
      if (stream.total) {
        // The combined sum kernel includes all 512 bytes. Correct the
        // final sector for the stored checksum, but CRC all ROM bytes.
        if (count == 510)
          excludedSum = uint16_t(block[510]) + block[511];
      } else
#endif
        for (uint16_t i = 0; i < count; ++i) checksum += block[i];

#if SD_OTHER_PREFETCH_ENABLED
      if (pipeline.extra) {
        writeSdOtherPrefetch(pipeline, stream, scope, 0x20000UL + addr + 512UL,
                            addr + 1024UL <= 0x10000UL,
#if OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT
                            nullptr, count ? SD_PAIR_BYTES : SD_PAIR_NONE,
                            count ? sendRomSector_WS : sendRomSectorNoSum_WS);
#else
                            readRomPair_WS, count ? SD_PAIR_BYTES : SD_PAIR_NONE);
#endif
      } else
#endif
#if OPTION_SD_OTHER_FASTCRC
        writeSdFastStream(stream, scope, block, 512, count != 0);
#else
        writeSdBufferBlock();
#endif
#else
      for (uint16_t w = 0; w < 512; w += 2)
        *((uint16_t *)(sdBuffer + w)) = readWord_WS(0x20000 + addr + w);

      // Witch carts checksum only the OS/BIOS banks. Exclude the stored checksum.
      if (!wsWitch || bank >= 0xfe) {
        const uint16_t count = progress == READ_STATE32(cartSize) - 512 ? 510 : 512;
        for (uint16_t i = 0; i < count; ++i)
          checksum += sdBuffer[i];
      }

      writeSdBufferBlock();
#endif
      progress += 512;
    }

#if OPTION_WS_ROM_FAST && OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD)
    if (!PcLink::usingPcStorage()) drawSdRomProgress(progress, READ_STATE32(cartSize));
    else
#endif
      draw_progressbar(progress, READ_STATE32(cartSize));
  }

#if OPTION_WS_ROM_FAST && SD_OTHER_PREFETCH_ENABLED
  finishSdOtherPrefetch(pipeline, stream);
#endif
#if OPTION_WS_ROM_FAST && OPTION_SD_OTHER_FASTCRC
  finishSdFastStream(stream, scope);
  if (stream.total) {
    rawCrc = stream.raw;
    supplied = true;
    checksum = uint16_t(stream.sum - excludedSum);
  }
#elif OPTION_WS_ROM_FAST && OPTION_SD_ROM_WRITE_FAST
  finishSdRomWrite(scope);
#else
  closeCurrentFile();
#endif

  // turn off LEDs (only for BANC33)
  finishRomLed_WS();

  return checksum;
}

static uint32_t sramBankGeometry_WS(uint16_t& end_bank) __attribute__((noinline));
static uint32_t sramBankGeometry_WS(uint16_t& end_bank) {
  uint32_t bank_size = (READ_STATE32(sramSize) << 7);
  end_bank = (bank_size >> 16);
  if (bank_size > 0x10000)
    bank_size = 0x10000;
  return bank_size;
}

static void __attribute__((noinline)) processSramReadR58_WS(uint32_t addr, uint32_t* errors) {
  for (uint32_t w = 0; w < 512; w++) {
    uint8_t value = readByte_WS(0x10000 + addr + w);
    if (errors) {
      if (value != sdBuffer[w])
        ++*errors;
    } else {
      sdBuffer[w] = value;
    }
  }
}

static void readSRAM_WS() {
  // generate fullname of rom file
  createFolderAndOpenFile("WS", "SAVE", romName, "save");

  uint16_t end_bank;
  uint32_t bank_size = sramBankGeometry_WS(end_bank);

  uint16_t bank = 0;

  do {
    dataOut_WS();
    writeByte_WSPort(0xc1, bank);

    dataIn_WS();
    for (uint32_t addr = 0; addr < bank_size; addr += 512) {
      // blink LED
      if ((addr & ((1 << 14) - 1)) == 0)
        blinkLED();

      // SRAM data on D0-D7, with A-1 to select high/low byte
      processSramReadR58_WS(addr, nullptr);

      writeSdBufferBlock();
    }
  } while (++bank < end_bank);

  closeAndShowDone();
}

static void showVerifyStartP17_WS() __attribute__((noinline));
static void showVerifyStartP17_WS() {
  printAndRefresh(UI_TEXT("Verifying... "));
}

static void verifySRAM_WS() {
  showVerifyStartP17_WS();

  if (openSelectedOrReportMissing()) {
    uint16_t end_bank;
    uint32_t bank_size = sramBankGeometry_WS(end_bank);
    uint16_t bank = 0;
    uint32_t write_errors = 0;

    do {
      dataOut_WS();
      writeByte_WSPort(0xc1, bank);

      dataIn_WS();
      for (uint32_t addr = 0; addr < bank_size && myFile.available(); addr += 512) {
        readSdBufferBlock();

        // SRAM data on D0-D7, with A-1 to select high/low byte
        processSramReadR58_WS(addr, &write_errors);
      }
    } while (++bank < end_bank);

    closeCurrentFile();

    if (write_errors == 0) {
      println_Msg(UI_SHARED(textPassed));
    } else {
      println_Msg(FS(SharedFlashText::textFailed));
      showVerificationErrorCount(write_errors);
    }
  }
}

static void selectSaveForWrite_WS(const __FlashStringHelper* caption) __attribute__((noinline));
static void showFileProgressP18_WS() __attribute__((noinline));
static void showFileProgressP18_WS() {
  print_Msg(filePath);
  printLineAndRefresh(FS(SharedFlashText::ellipsis));
}

static void browseWriteFileP31_WS(const __FlashStringHelper* caption) __attribute__((noinline));
static void browseWriteFileP31_WS(const __FlashStringHelper* caption) {
  filePath[0] = 0;
  changeToStorageRoot();
  fileBrowser(caption);
  appendSelectedFilePath();
}

static void selectSaveForWrite_WS(const __FlashStringHelper* caption) {
  browseWriteFileP31_WS(caption);

  clearAndPrintFlash(FS(SharedFlashText::textWriting));
  showFileProgressP18_WS();
}

static void writeSRAM_WS() {
  selectSaveForWrite_WS(FS(SharedFlashText::textSelectSavFile));

  if (openSelectedOrReportMissing()) {
    uint16_t end_bank;
    uint32_t bank_size = sramBankGeometry_WS(end_bank);

    uint16_t bank = 0;
    dataOut_WS();
    do {
      writeByte_WSPort(0xc1, bank);

      for (uint32_t addr = 0; addr < bank_size && myFile.available(); addr += 512) {
        // blink LED
        if ((addr & ((1 << 14) - 1)) == 0)
          blinkLED();

        readSdBufferBlock();

        // SRAM data on D0-D7, with A-1 to select high/low byte
        for (uint32_t w = 0; w < 512; w++)
          writeByte_WS(0x10000 + addr + w, sdBuffer[w]);
      }
    } while (++bank < end_bank);

    closeCurrentFile();

    printLineAndRefresh(UI_TEXT("Writing finished"));
  }
}

static void issueEepromRead_WS(uint16_t address) __attribute__((noinline));
static void __attribute__((noinline)) outputEepromR62_WS() {
  dataOut_WS();
  writeByte_WSPort(0xc6, wsEepromShiftReg[0]);
  writeByte_WSPort(0xc7, wsEepromShiftReg[1]);
}

static void issueEepromRead_WS(uint16_t address) {
  generateEepromInstruction_WS(wsEepromShiftReg, 0x2, address);

  outputEepromR62_WS();
  writeByte_WSPort(0xc8, 0x10);

  // MMC will shift out from port 0xc7 to 0xc6
  // and shift in 16bits into port 0xc5 to 0xc4
  pulseCLK_WS(1 + 32 + 3);

  dataIn_WS();
}

static uint16_t eepromGeometry_WS(uint32_t& eepromSize) __attribute__((noinline));
static uint16_t eepromGeometry_WS(uint32_t& eepromSize) {
  eepromSize = (READ_STATE32(sramSize) << 7);
  return eepromSize < 512 ? eepromSize : 512;
}

static void readEEPROM_WS() {
  // generate fullname of eep file
  createFolderAndOpenFile("WS", "SAVE", romName, "eep");

  uint32_t eepromSize;
  uint16_t bufSize = eepromGeometry_WS(eepromSize);

  for (uint32_t i = 0; i < eepromSize; i += bufSize) {
    for (uint16_t j = 0; j < bufSize; j += 2) {
      // blink LED
      if ((j & 0x1f) == 0x00)
        blinkLED();

      issueEepromRead_WS((i + j) >> 1);
      sdBuffer[j] = readByte_WSPort(0xc4);
      sdBuffer[j + 1] = readByte_WSPort(0xc5);
    }

    writeFromSdBuffer(bufSize);
  }

  closeCurrentFile();

  printDoneLine();
}

static void verifyEEPROM_WS() {
  showVerifyStartP17_WS();

  if (openSelectedOrReportMissing()) {
    uint32_t write_errors = 0;
    uint32_t eepromSize;
    uint16_t bufSize = eepromGeometry_WS(eepromSize);

    for (uint32_t i = 0; i < eepromSize; i += bufSize) {
      readIntoSdBuffer(bufSize);

      for (uint16_t j = 0; j < bufSize; j += 2) {
        // blink LED
        if ((j & 0x1f) == 0x00)
          blinkLED();

        issueEepromRead_WS((i + j) >> 1);
        if (readByte_WSPort(0xc4) != sdBuffer[j])
          write_errors++;

        if (readByte_WSPort(0xc5) != sdBuffer[j + 1])
          write_errors++;
      }
    }

    closeCurrentFile();

    if (write_errors == 0) {
      println_Msg(UI_SHARED(textPassed));
    } else {
      println_Msg(FS(SharedFlashText::textFailed));
      showVerificationErrorCount(write_errors);
    }
  }
}

static void writeEEPROM_WS() {
  selectSaveForWrite_WS(FS(SharedFlashText::textSelectEepFile));

  if (openSelectedOrReportMissing()) {
    uint32_t eepromSize;
    uint16_t bufSize = eepromGeometry_WS(eepromSize);

    for (uint32_t i = 0; i < eepromSize; i += bufSize) {
      readIntoSdBuffer(bufSize);

      for (uint16_t j = 0; j < bufSize; j += 2) {
        // blink LED
        if ((j & 0x1f) == 0x00)
          blinkLED();

        generateEepromInstruction_WS(wsEepromShiftReg, 0x1, ((i + j) >> 1));

        outputEepromR62_WS();
        writeByte_WSPort(0xc4, sdBuffer[j]);
        writeByte_WSPort(0xc5, sdBuffer[j + 1]);
        writeByte_WSPort(0xc8, 0x20);

        // MMC will shift out from port 0xc7 to 0xc4
        pulseCLK_WS(1 + 32 + 3);

        dataIn_WS();
        do {
          pulseCLK_WS(128);
        } while ((readByte_WSPort(0xc8) & 0x02) == 0x00);
      }
    }

    closeCurrentFile();

    printDoneLine();
  }
}

static void writeWitchOS_WS() {
  // make sure that OS sectors not protected
  driveAndUnlockFlash_WS();
  writeWord_WS(0xe0aaa, 0x9090);

  dataIn_WS();
  if (readWord_WS(0xe0004) || readWord_WS(0xe4004) || readWord_WS(0xec004) || readWord_WS(0xee004)) {
    display_Clear();
    print_Error(UI_TEXT("OS sectors are protected!"));
  } else {
    browseWriteFileP31_WS(F("Select fbin file"));

    display_Clear();

    if (openSelectedOrReportMissing()) {
      printLineAndRefresh(UI_TEXT("Erasing OS..."));
      eraseWitchFlashSector_WS(0xe0000);
      eraseWitchFlashSector_WS(0xe4000);
      eraseWitchFlashSector_WS(0xec000);
      eraseWitchFlashSector_WS(0xee000);

      print_Msg(UI_TEXT("Flashing OS "));
      showFileProgressP18_WS();

      uint32_t fbin_length = currentFileLength();
      uint32_t i, bytes_read;
      uint16_t pd;
      uint8_t key;

      // OS size seems limit to 64KBytes
      // last 16 bytes contains jmpf code and block count (written by BIOS)
      if (fbin_length > 65520)
        fbin_length = 65520;

      // enter fast program mode
      driveAndUnlockFlash_WS();
      writeWord_WS(0x80aaa, 0x2020);

      // 128bytes per block
      for (i = 0; i < fbin_length; i += 128) {
        // blink LED
        if ((i & 0x3ff) == 0)
          blinkLED();

        // reset key
        key = 0xff;
        bytes_read = readIntoSdBuffer(128);

        for (uint32_t j = 0; j < bytes_read; j += 2) {
          // for each decoded[n] = encoded[n] ^ key
          // where key = encoded[n - 1]
          // key = 0xff when n = 0, 0 <= n < 128
          pd = ((sdBuffer[j] ^ key) | ((sdBuffer[j + 1] ^ sdBuffer[j]) << 8));
          key = sdBuffer[j + 1];

          fastProgramWitchFlash_WS(0xe0000 + i + j, pd);
        }
      }

      // write jmpf instruction and block counts at 0xe0000
      memcpy_P(sdBuffer, wwLaunchCode, 8);
      *((uint16_t *)(sdBuffer + 6)) = ((i >> 7) & 0xffff);

      for (uint32_t i = 0; i < 8; i += 2)
        fastProgramWitchFlash_WS(0xefff0 + i, *((uint16_t *)(sdBuffer + i)));

      // leave fast program mode
      dataOut_WS();
      writeWord_WS(0xe0000, 0x9090);
      writeWord_WS(0xe0000, 0xf0f0);

      closeCurrentFile();

      printDoneLine();
    }
  }

  dataOut_WS();
  writeWord_WS(0x80000, 0xf0f0);
}

static void fastProgramWitchFlash_WS(uint32_t addr, uint16_t data) {
  dataOut_WS();

  writeWord_WS(addr, 0xa0a0);
  writeWord_WS(addr, data);

  dataIn_WS();
  while (readWord_WS(addr) != data)
    ;
}

static void eraseWitchFlashSector_WS(uint32_t sector_addr) {
  // blink LED
  blinkLED();

  driveAndUnlockFlash_WS();
  writeWord_WS(0x80aaa, 0x8080);
  unlockWordFlash_WS();
  writeWord_WS(sector_addr, 0x3030);

  dataIn_WS();
  while ((readWord_WS(sector_addr) & 0x0080) == 0x0000)
    ;
}

static boolean compareChecksum_WS(uint16_t checksum, uint32_t rawCrc, bool supplied) {
  char result[11];
  formatWordHex(result, wsGameChecksum);
  result[4] = '(';
  formatWordHex(result + 5, checksum);
  result[9] = ')';
  result[10] = '\0';
  print_Msg(UI_SHARED(textResult));
  print_Msg(result);

  if (checksum == wsGameChecksum) {
    println_Msg(UI_TEXT(" matches."));

    // Compare CRC32 to database and rename ROM if found
    // Arguments: database name, precalculated crc string or 0 to calculate, rename rom or not, starting offset
#if OPTION_WS_ROM_FAST && OPTION_SD_OTHER_FASTCRC
    if (supplied) compareCRCWithSource("ws.txt", rawCrc, 1, 0, true);
    else
#else
    (void)rawCrc;
    (void)supplied;
#endif
      compareCRC("ws.txt", 0, 1, 0);

    return 1;
  } else {
    printBlankLine();
    print_Error(UI_SHARED(textChecksumError));
    return 0;
  }
}

static void writeByte_WSPort(uint8_t port, uint8_t data) {
  PORTF = (port & 0x0f);
  PORTL = (port >> 4);

  // switch CART(PH3), MMC(PH4) to LOW
  PORTH &= ~((1 << 3) | (1 << 4));

  // set data
  PORTC = data;

  // switch WE(PH5) to LOW
  PORTH &= ~(1 << 5);
  NOP;

  // switch WE(PH5) to HIGH
  PORTH |= (1 << 5);
  NOP;
  NOP;

  // switch CART(PH3), MMC(PH4) to HIGH
  PORTH |= ((1 << 3) | (1 << 4));
}

static uint8_t readByte_WSPort(uint8_t port) {
  PORTF = (port & 0x0f);
  PORTL = (port >> 4);

  // switch CART(PH3), MMC(PH4) to LOW
  PORTH &= ~((1 << 3) | (1 << 4));

  // switch OE(PH6) to LOW
  PORTH &= ~(1 << 6);
  NOP;
  NOP;
  NOP;

  uint8_t ret = PINC;

  // switch OE(PH6) to HIGH
  PORTH |= (1 << 6);

  // switch CART(PH3), MMC(PH4) to HIGH
  PORTH |= ((1 << 3) | (1 << 4));

  return ret;
}

static void writeWord_WS(uint32_t addr, uint16_t data) {
  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x0f;

  PORTC = data & 0xff;
  PORTA = (data >> 8);

  // switch CART(PH3) and WE(PH5) to LOW
  PORTH &= ~((1 << 3) | (1 << 5));
  NOP;

  // switch CART(PH3) and WE(PH5) to HIGH
  PORTH |= (1 << 3) | (1 << 5);
  NOP;
  NOP;
}

static uint16_t readWord_WS(uint32_t addr) {
  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x0f;

  // switch CART(PH3) and OE(PH6) to LOW
  PORTH &= ~((1 << 3) | (1 << 6));
  NOP;
  NOP;
  NOP;

  uint16_t ret = ((PINA << 8) | PINC);

  // switch CART(PH3) and OE(PH6) to HIGH
  PORTH |= (1 << 3) | (1 << 6);

  return ret;
}

static void writeByte_WS(uint32_t addr, uint8_t data) {
  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x0f;

  PORTC = data;

  // switch CART(PH3) and WE(PH5) to LOW
  PORTH &= ~((1 << 3) | (1 << 5));
  NOP;

  // switch CART(PH3) and WE(PH5) to HIGH
  PORTH |= (1 << 3) | (1 << 5);
  NOP;
  NOP;
}

static uint8_t readByte_WS(uint32_t addr) {
  PORTF = addr & 0xff;
  PORTK = (addr >> 8) & 0xff;
  PORTL = (addr >> 16) & 0x0f;

  // switch CART(PH3) and OE(PH6) to LOW
  PORTH &= ~((1 << 3) | (1 << 6));
  NOP;
  NOP;
  NOP;

  uint8_t ret = PINC;

  // switch CART(PH3) and OE(PH6) to HIGH
  PORTH |= (1 << 3) | (1 << 6);

  return ret;
}

static void unprotectEEPROM_WS() {
  generateEepromInstruction_WS(wsEepromShiftReg, 0x0, 0x3);

  outputEepromR62_WS();
  writeByte_WSPort(0xc8, 0x40);

  // MMC will shift out port 0xc7 to 0xc6 to EEPROM
  pulseCLK_WS(1 + 16 + 3);
}

// generate data for port 0xc6 to 0xc7
// number of CLK pulses needed for each instruction is 1 + (16 or 32) + 3
static void generateEepromInstruction_WS(uint8_t *instruction, uint8_t opcode, uint16_t addr) {
  const bool large = READ_STATE32(sramSize) > 1;
  uint16_t bits;
  if (opcode == 0) {
    const uint8_t command = 16 | (addr & 3);
    bits = large ? (uint16_t)command << 8 : (uint16_t)command << 4;
  } else {
    const uint16_t prefix = 4 | (opcode & 3);
    bits = large ? (prefix << 10) | (addr & 0x3ff)
                 : (prefix << 6) | (addr & 0x3f);
  }
  instruction[0] = (uint8_t)bits;
  instruction[1] = (uint8_t)(bits >> 8);
}

// 2003 MMC need to be unlock,
// or it will reject all reading and bank switching
// All signals' timing are analyzed by using LogicAnalyzer
static boolean unlockMMC2003_WS() {
  // initialize all control pin state
  // RST(PH0) and CLK(PE3or5) to LOW
  // CART(PH3) MMC(PH4) WE(PH5) OE(PH6) to HIGH
  PORTH &= ~(1 << 0);
  PORTE &= ~(1 << WS_CLK_BIT);
  PORTH |= ((1 << 3) | (1 << 4) | (1 << 5) | (1 << 6));

  // switch RST(PH0) to HIGH
  PORTH |= (1 << 0);

  PORTF = 0x0a;
  PORTL = 0x05;
  pulseCLK_WS(3);

  PORTF = 0x05;
  PORTL = 0x0a;
  pulseCLK_WS(4);

  // MMC is outputing something on IO? pin synchronized with CLK
  // so still need to pulse CLK until MMC is ok to work
  pulseCLK_WS(18);

  // unlock procedure finished
  // see if we can set bank number to MMC
  dataOut_WS();
  writeByte_WSPort(0xc2, 0xaa);
  writeByte_WSPort(0xc3, 0x55);

  dataIn_WS();
  if (readByte_WSPort(0xc2) == 0xaa && readByte_WSPort(0xc3) == 0x55) {
    // now set initial bank number to MMC
    dataOut_WS();
    writeByte_WSPort(0xc0, 0x2f);
    writeByte_WSPort(0xc1, 0x3f);
    writeByte_WSPort(0xc2, 0xff);
    writeByte_WSPort(0xc3, 0xff);
    return true;
  }

  return false;
}

// doing a L->H on CLK pin
static void pulseCLK_WS(uint8_t count) {
  uint8_t tic;

  // about 384KHz, 50% duty cycle
  asm volatile("L0_%=:\n\t"
               "cpi %[count], 0\n\t"
               "breq L3_%=\n\t"
               "dec %[count]\n\t"
               "cbi %[porte], %[ws_clk_bit]\n\t"
               "ldi %[tic], 6\n\t"
               "L1_%=:\n\t"
               "dec %[tic]\n\t"
               "brne L1_%=\n\t"
               "sbi %[porte], %[ws_clk_bit]\n\t"
               "ldi %[tic], 5\n\t"
               "L2_%=:\n\t"
               "dec %[tic]\n\t"
               "brne L2_%=\n\t"
               "rjmp L0_%=\n\t"
               "L3_%=:\n\t"
               : [tic] "=&d"(tic), [count] "+d"(count)
               : [porte] "I"(_SFR_IO_ADDR(PORTE)), [ws_clk_bit] "I"(WS_CLK_BIT)
               : "cc");
}

static void dataIn_WS() {
  DDRC = 0x00;
  DDRA = 0x00;

  // some game's ROM chip needs internal-pullup be disabled to work properly
  // ex: Mobile Suit Gundam Vol.2 - JABURO (MX23L6410MC-12 Mask ROM)
  PORTC = 0x00;
  PORTA = 0x00;
}

static void dataOut_WS() {
  DDRC = 0xff;
  DDRA = 0xff;
}

#endif
//******************************************
// End of File
//******************************************
