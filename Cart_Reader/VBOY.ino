//******************************************
// VIRTUALBOY MODULE
//******************************************
#ifdef ENABLE_VBOY
// Nintendo VirtualBoy
// Cartridge Pinout
// 60P 2.00mm pitch connector
//
//                 TOP SIDE             BOTTOM SIDE
//                           +-------+
//                      GND -| 1   2 |- GND
// /WE0 (SRAM WRITE ENABLE) -| 3   4 |- nc
//                       nc -| 5   6 |- /CS1 (SRAM ENABLE)
//               CS2 (SRAM) -| 7   8 |- VCC(+5V)
//                       nc -| 9  10 |- A23
//                      A19 -| 11 12 |- A22
//                      A18 -| 13 14 |- A21
//                       A8 -| 15 16 |- A20
//                       A7 -| 17 18 |- A9
//                       A6 -| 19 20 |- A10
//                       A5 -| 21 22 |- A11
//                       A4 -| 23 24 |- A12
//                       A3 -| 25 26 |- A13
//                       A2 -| 27 28 |- A14
//                       A1 -| 29 30 |- A15
//                /CE (ROM) -| 31 32 |- A16
//                      GND -| 33 34 |- A17
//                      /OE -| 35 36 |- VCC(+5V)
//                       D8 -| 37 38 |- D7
//                       D0 -| 39 40 |- D15
//                       D9 -| 41 42 |- D6
//                       D1 -| 43 44 |- D14
//                      D10 -| 45 46 |- D5
//                       D2 -| 47 48 |- D13
//                      D11 -| 49 50 |- D4
//                       D3 -| 51 52 |- D12
//                 VCC(+5V) -| 53 54 |- VCC(+5V)
//                       nc -| 55 56 |- nc
//                       nc -| 57 58 |- nc
//                      GND -| 59 60 |- GND
//                           +-------+
//

// CONTROL PINS:
// CS2(SRAM)               - (PH0) - VBOY PIN 7  - SNES RST
// /CE(ROM)                - (PH3) - VBOY PIN 31 - SNES /CS
// /CS1(SRAM ENABLE)       - (PH4) - VBOY PIN 6  - SNES /IRQ
// /WE0(SRAM WRITE ENABLE) - (PH5) - VBOY PIN 3  - SNES /WR
// /OE                     - (PH6) - VBOY PIN 35 - SNES /RD

// NOT CONNECTED:
// CLK(PH1) - N/C

//******************************************
// SETUP
//******************************************
void setup_VBOY() {
  // Request 5V
  setVoltage(VOLTS_SET_5V);

  // Set Address Pins to Output
  //A0-A7
  setupSharedBusR49();
  DDRA = 0x00;

  // Setting Control Pins to HIGH
  //       ---(PH1)   /CE(PH3)   /CS1(PH4)  /WE0(PH5)  /OE(PH6)
  PORTH |= (1 << 1) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6);
  // Set CS2(PH0) to LOW
  PORTH &= ~(1 << 0);

  // Set Unused Pins HIGH
  PORTJ |= (1 << 0);  // TIME(PJ0)

  // Reset Rom/Sram values
  WRITE_STATE32(cartSize, 0);
  WRITE_STATE32(sramSize, 0);

  getCartInfo_VB();

  mode = CORE_VBOY;
}

//******************************************
//  MENU
//******************************************
// Base Menu

// Manual Rom size selection Menu
static const char* const VBRomSizeMenu[] PROGMEM = { SharedFlashText::text64KB, SharedFlashText::text512KB, SharedFlashText::text1MB, SharedFlashText::text2MB, SharedFlashText::text4MB };

void vboyMenu() {
  uint8_t mainMenu = chooseFlashMenuOption(F("VIRTUALBOY MENU"), saveSizeOperationsMenu, 5);

  switch (mainMenu) {
    case 0:
      // Read ROM
      changeToStorageRoot();
      readROM_VB();
      changeToStorageRoot();
      break;

    case 1:
      // Read SRAM
      if (READ_STATE32(sramSize)) {
        changeToStorageRoot();
        clearAndRefreshFlashLine(FS(SharedFlashText::textReadingSRAM));
        readSRAM_VB();
        changeToStorageRoot();
      } else {
        print_Error(UI_SHARED(textCartHasNoSRAM));
      }
#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
      // Wait for user input
      // Prints string out of the common strings array either with or without newline
      promptAndWaitForButton();
#endif
      break;

    case 2:
      // Write SRAM
      if (READ_STATE32(sramSize)) {
        // Change working dir to root
        changeToStorageRoot();
        fileBrowser(FS(SharedFlashText::textSelectSRMFile));
        display_Clear();
        writeSRAM_VB();
        WRITE_STATE32(writeErrors, verifySRAM_VB());
        if (READ_STATE32(writeErrors) == 0) {
          printLineAndRefresh(UI_SHARED(textSRAMVerifiedOK));
        } else {
          showVerificationErrorCount(READ_STATE32(writeErrors));
        }
      } else {
        print_Error(UI_SHARED(textCartHasNoSRAM));
      }
#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
      // Wait for user input
      // Prints string out of the common strings array either with or without newline
      promptAndWaitForButton();
#endif
      break;

    case 3:
      // Set Rom size manually
      setRomSize();
      break;

    case 4:
      // reset
      resetArduino();
      break;
  }
}

//******************************************
//  LOW LEVEL FUNCTIONS
//******************************************

void writeByte_VB(unsigned long myAddress, byte myData) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;

  __asm__("nop\n\t");

  PORTA = myData;

  // Set CS2(PH0), /CE(PH3), /OE(PH6) to HIGH
  PORTH |= (1 << 0) | (1 << 3) | (1 << 6);
  // Set /CS1(PH4), /WE0(PH5) to LOW
  PORTH &= ~(1 << 4) & ~(1 << 5);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Set CS2(PH0), /CS1(PH4), /WE0(PH5) to HIGH
  PORTH |= (1 << 0) | (1 << 4) | (1 << 5);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");
}

word readWord_VB(unsigned long myAddress) {
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;

  __asm__("nop\n\t");

  // Set CS2(PH0), /CS1(PH4), /WE0(PH5) to HIGH
  PORTH |= (1 << 0) | (1 << 4) | (1 << 5);
  // Set /CE(PH3), /OE(PH6) to LOW
  PORTH &= ~(1 << 3) & ~(1 << 6);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  word tempWord = ((PINA & 0xFF) << 8) | (PINC & 0xFF);

  // Set /CE(PH3), /OE(PH6) to HIGH
  PORTH |= (1 << 3) | (1 << 6);
  // Setting CS2(PH0) LOW
  PORTH &= ~(1 << 0);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  return tempWord;
}

byte readByte_VB(unsigned long myAddress) {  // SRAM BYTE
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  PORTL = (myAddress >> 16) & 0xFF;

  __asm__("nop\n\t");

  // Set CS2(PH0), /CE(PH3), /WE0(PH5) to HIGH
  PORTH |= (1 << 0) | (1 << 3) | (1 << 5);
  // Set /CS1(PH4), /OE(PH6) to LOW
  PORTH &= ~(1 << 4) & ~(1 << 6);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  byte tempByte = PINA;

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  // Set /CS1(PH4), /OE(PH6) to HIGH
  PORTH |= (1 << 3) | (1 << 6);
  // Setting CS2(PH0) LOW
  PORTH &= ~(1 << 0);

  __asm__("nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t"
          "nop\n\t");

  return tempByte;
}

// Switch data pins to write
void dataOut_VB() {
  DDRC = 0xFF;
  DDRA = 0xFF;
}

// Switch data pins to read
void dataIn_VB() {
  DDRC = 0x00;
  DDRA = 0x00;
}

//******************************************
// CART INFO
//******************************************

void getCartInfo_VB() {
  // Set control
  dataIn_VB();

  for (byte units64K = 1; units64K <= 64; units64K <<= 1) {
    // Get PcConsole
    word vbSerial = readWord_VB((uint32_t(units64K) << 15) - 0x102);  // Cart PcConsole

    // Get Rom/Sram sizes for known serials
    static const uint16_t serials[] PROGMEM = {
      0x3431,  // 41 = Robonaut
      0x4D54,  // MT = Mario's Tennis
      0x4832,  // H2 = Panic Bomber/Tobidase! Panibomb
      0x5350,  // SP = Space Invaders
      0x5353,  // SS = Space Squash
      0x5452,  // TR = V-Tetris
      0x494D,  // IM = Insmouse no Yakata
      0x4A42,  // JB = Jack Bros.
      0x4D43,  // MC = Mario Clash
      0x5245,  // RE = Red Alarm
      0x4833,  // H3 = Vertical Force
      0x5642,  // VB = Virtual Bowling
      0x4A56,  // JV = Virtual Lab
      0x5650,  // VP = Virtual League Baseball/Virtual Pro Yakyuu '95
      0x5042,  // PB = 3-D Tetris
      0x4750,  // GP = Galactic Pinball
      0x5344,  // SD = SD Gundam Dimension War
      0x5442,  // TB = Teleroboxer
      0x5646,  // VF = Virtual Fishing
      0x5647,  // VG = Golf/T&E Virtual Golf
      0x4E46,  // NF = Nester's Funky Bowling
      0x5745,  // WE = Waterworld
      0x5743,  // WC = Virtual Boy Wario Land
      0x4644,  // FD = Hyper Fighting
      0x575A,  // WZ = Virtual WarZone
    };
    // End index (exclusive) and capacity flags for each run of serials.
    static const struct { byte end, flags; } groups[] PROGMEM = {
      {1, 0x01},
      {6, 0x08},
      {14, 0x10},
      {19, 0x90},
      {22, 0x20},
      {23, 0xA0},
      {25, 0xC0},
    };
    for (byte i = 0; i < sizeof(serials) / sizeof(serials[0]); ++i) {
      if (vbSerial != pgm_read_word(&serials[i])) continue;
      byte group = 0;
      while (i >= pgm_read_byte(&groups[group].end)) ++group;
      const byte flags = pgm_read_byte(&groups[group].flags);
      WRITE_STATE32(cartSize, (uint32_t)(flags & 0x7F) << 16);
      if (flags & 0x80) WRITE_STATE32(sramSize, 0x2000);
      break;
    }

    if (READ_STATE32(cartSize))
      break;
  }

  // Get name
  for (byte c = 0; c < 20; c += 2) {
    // split word
    word myWord = readWord_VB((READ_STATE32(cartSize) - 0x220 + c) / 2);
    byte loByte = myWord & 0xFF;
    byte hiByte = myWord >> 8;

    // write to buffer
    sdBuffer[c] = hiByte;
    sdBuffer[c + 1] = loByte;
  }
  byte myLength = 0;
  for (unsigned int i = 0; i < 20; i++) {
    if (((char(sdBuffer[i]) >= 48 && char(sdBuffer[i]) <= 57) || (char(sdBuffer[i]) >= 65 && char(sdBuffer[i]) <= 122)) && myLength < 15) {
      romName[myLength] = char(sdBuffer[i]);
      myLength++;
    }
  }

  clearAndPrintFlashLine(UI_SHARED(textCartInfo));
  printSpaceLine();
  showRomNameLine();

  print_Msg(FS(FSTRING_SIZE));
  if (READ_STATE32(cartSize) == 0) {
    println_Msg(UI_TEXT("Unknown (set manually)"));
  }
  else if (READ_STATE32(cartSize) < 0x100000) {
    printKibibytes(READ_STATE32(cartSize));
    println_Msg(UI_SHARED(textKBit));
  } else {
    printRomMegabits(READ_STATE32(cartSize));
    println_Msg(UI_SHARED(textMBit));
  }

  print_Msg(UI_SHARED(textSram));
  if (READ_STATE32(sramSize) > 0) {
    print_Msg(READ_STATE32(sramSize) * 8 / 1024);
    println_Msg(UI_SHARED(textKBit));
  } else
    println_Msg(UI_SHARED(textNone));
  printSpaceLine();

#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
  // Wait for user input
  // Prints string out of the common strings array either with or without newline
  promptAndWaitForButton();
#endif
}

//******************************************
// READ CODE
//******************************************

void readROM_VB() {
  dataIn_VB();

  createFolderAndOpenFile("VBOY", "ROM", romName, "vb");

  word d = 0;
  uint32_t progress = 0;
  startProgressBar(READ_STATE32(cartSize));
  // HYPER FIGHTING FIX
  // VIRTUAL BOY ADDRESSING IS TOP DOWN
  // ONLY FOR HYPER FIGHTING PLUGIN WITH ALL ADDRESS LINES CONNECTED
  // NORMAL PLUGIN DOES NOT HAVE THE UPPER ADDRESS LINES CONNECTED
  if (READ_STATE32(cartSize) == 0x400000) {
    unsigned long romData = 0x1000000 - (READ_STATE32(cartSize) / 2);
    for (unsigned long currBuffer = romData; currBuffer < 0x1000000; currBuffer += 256) {
      for (int currWord = 0; currWord < 256; currWord++) {
        word myWord = readWord_VB(currBuffer + currWord);
        // Split word into two bytes
        sdBuffer[d] = ((myWord >> 8) & 0xFF);
        sdBuffer[d + 1] = (myWord & 0xFF);
        d += 2;
      }
      writeSdBufferBlock();
      d = 0;
      progress += 512;
      drawSdRomProgress(progress, READ_STATE32(cartSize));
    }
  } else {
    for (unsigned long currBuffer = 0; currBuffer < READ_STATE32(cartSize) / 2; currBuffer += 256) {
      for (int currWord = 0; currWord < 256; currWord++) {
        word myWord = readWord_VB(currBuffer + currWord);
        // Split word into two bytes
        sdBuffer[d] = ((myWord >> 8) & 0xFF);
        sdBuffer[d + 1] = (myWord & 0xFF);
        d += 2;
      }
      writeSdBufferBlock();
      d = 0;
      progress += 512;
      drawSdRomProgress(progress, READ_STATE32(cartSize));
    }
  }
  closeCurrentFile();

  // Compare CRC32 to database and rename ROM if found
  // Arguments: database name, precalculated crc string or 0 to calculate, rename rom or not, starting offset
  compareCRC("vb.txt", 0, 1, 0);

#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
  // Wait for user input
  blankLineAndWaitForButton();
#endif
}

//******************************************
// SRAM
//******************************************

void writeSRAM_VB() {
  dataOut_VB();

  appendPathAndShowWritingProgress();

  {
    requireSelectedFileForRead();
    for (unsigned long currByte = 0; currByte < sramSize; currByte++) {
      //        writeWord_VB(currByte, ((myFile.read() << 8 ) & 0xFF));
      writeByte_VB(currByte, (readCurrentFileByte()));
    }
    closeAndShowDone();
  }
  dataIn_VB();
}

void readSRAM_VB() {
  dataIn_VB();

  createFolder("VBOY", "SAVE", romName, "srm");

  advanceDumpFolderNumber();

  requireOutputOrSdError();
  for (unsigned long currBuffer = 0; currBuffer < READ_STATE32(sramSize); currBuffer += 512) {
    for (int currByte = 0; currByte < 512; currByte++) {
      byte myByte = readByte_VB(currBuffer + currByte);
      sdBuffer[currByte] = myByte;
    }
    writeSdBufferBlock();
  }
  closeAndShowSaveFolder();
}

unsigned long verifySRAM_VB() {
  dataIn_VB();
  resetVerifyCount(writeErrors);

  {
    requireSelectedFileForRead();
    for (unsigned long currBuffer = 0; currBuffer < READ_STATE32(sramSize); currBuffer += 512) {
      for (int currByte = 0; currByte < 512; currByte++) {
        byte myByte = readByte_VB(currBuffer + currByte);
        sdBuffer[currByte] = myByte;
      }
      for (int i = 0; i < 512; i++) {
        if (readCurrentFileByte() != sdBuffer[i]) {
          countVerifyMismatch(writeErrors);
        }
      }
    }
    closeCurrentFile();
  }

  return READ_STATE32(writeErrors);
}

//******************************************
// SET ROM SIZE MANUALLY
//******************************************

void setRomSize() {
  unsigned char VBRomSize;
  VBRomSize = chooseFlashMenuOption(FS(SharedFlashText::textSelectRomSizeShort), VBRomSizeMenu, 5);
  static const byte units64K[] PROGMEM = { 1, 8, 16, 32, 64 };
  if (VBRomSize < sizeof(units64K))
    WRITE_STATE32(cartSize, uint32_t(pgm_read_byte(&units64K[VBRomSize])) << 16);
  getCartInfo_VB();
}
#endif
//******************************************
// End of File
//******************************************
