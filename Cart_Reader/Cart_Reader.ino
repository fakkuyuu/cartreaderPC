/**********************************************************************************
                    Cartridge Reader for Arduino Mega2560

   This project represents a community-driven effort to provide
   an easy to build and easy to modify cartridge dumper.

   SD lib: https://github.com/greiman/SdFat
   LCD lib: https://github.com/olikraus/u8g2
   Neopixel lib: https://github.com/adafruit/Adafruit_NeoPixel
   Rotary Enc lib: https://github.com/mathertel/RotaryEncoder
   SI5351 lib: https://github.com/etherkit/Si5351Arduino
   RTC lib: https://github.com/adafruit/RTClib
   Frequency lib: https://github.com/PaulStoffregen/FreqCount

   Thanks to:
   MichlK - ROM Reader for Super Nintendo
   Jeff Saltzman - 4-Way Button
   Wayne and Layne - Video Game Shield menu
   skaman - Cart ROM READER SNES ENHANCED, Famicom Cart Dumper, 2600, 5200, 7800, ARC, ATARI8, BALLY, C64, COLV, FAIRCHILD,
   INTV, LEAP, LJ, LJPRO, MSX, ODY2, PCW, POKEMINI, PV1000, PYUUTA, RCA, TI99, TRS80, VBOY, VECTREX, WSV, VIC20, VSMILE modules
   Tamanegi_taro - PCE and Satellaview modules
   splash5 - GBSmart, Wonderswan, NGP and Super A'can modules
   partlyhuman - Casio Loopy & Atari Lynx module
   hkz & themanbehindthecurtain - N64 flashram commands
   Andrew Brown & Peter Den Hartog - N64 controller protocol
   libdragon - N64 controller checksum functions
   Angus Gratton - CRC32
   Snes9x - SuperFX sram fix
   insidegadgets - GBCartRead
   RobinTheHood - GameboyAdvanceRomDumper
   Gens-gs - Megadrive checksum
   fceux - iNes header
   PsyK0p4T - Sufami Turbo module
   LuigiBlood - SNES Game Processor RAM Cassette module
   herzmx - CPS3 module

   And a special Thank You to all coders and contributors on Github and the Arduino forum:
   Ancyker, Andy-miles, BacteriaMage, Borti4938, Breyell, ButThouMust, CaitSith2, Chomemel, Dakkaron, Ducky92, Fakkuyuu, Gemarcano,
   Hxlnt, InvalidInterrupt, Jiyunomegami, Joshman196, Karimhadjsalem, Kreeblah, Lesserkuma, LuigiBlood, Majorpbx, Mattiacci, Modman,
   Niklasweber, Nsx0r, Partlyhuman, Philenotfound, Pickle, Plaidpants, PsychoFox11, PsyK0p4T, Qufb, RWeick, Ramapcsx2, Sakman55,
   Scrap-a, Sdhizumi, Smesgr9000, Splash5, Tombo89, Uzlopak, Vogelfreiheit, Vpelletier, Wfmarques

   And to nocash for figuring out the secrets of the SFC Nintendo Power cartridge.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.

**********************************************************************************/

#include "SharedFlashText.h"
#include "OSCR.h"
#include "AutoOptimize.h"
#include "ReaderBus.h"
#include "CompactLoops.h"
#include "CompactState.h"
#include "CompactMenus.h"
#include "CompactUi.h"
#include "StandaloneAuto.h"
#include "ConnectedReaderDisplay.h"
#include "SdCrcReadback.h"
#include "SdCrc32Avr.h"
#if SD_STREAM_FASTCRC_ENABLED
#include "SdFastCrcFused.h"
#endif
#if defined(ENABLE_SNES) && (OPTION_SNES_SD_FASTCRC || OPTION_SD_ROM_WRITE_FAST)
#include "SnesSdFastCrc.h"
#endif
#if OPTION_SD_ROM_WRITE_FAST || SD_OTHER_FASTCRC_ENABLED
#include "SdRomWriteScope.h"
#endif
#if OPTION_SD_ROM_WRITE_FAST
static void beginSdRomWrite(SdRomWriteScope& scope, uint32_t bytes);
static void finishSdRomWrite(SdRomWriteScope& scope);
#endif
#if SD_OTHER_FASTCRC_ENABLED
static void beginSdFastStream(SdRomFastStream& stream, uint32_t bytes);
static void writeSdFastStream(SdRomFastStream& stream, SdRomWriteScope& scope,
                              const uint8_t* data, uint16_t count, bool sumBytes);
static void finishSdFastStream(SdRomFastStream& stream, SdRomWriteScope& scope);
#endif
#if SD_OTHER_FASTCRC_ENABLED && OPTION_SD_ROM_WRITE_FAST && OPTION_SD_OTHER_PREFETCH && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && defined(__AVR_ATmega2560__)
#define SD_OTHER_PREFETCH_ENABLED 1
#else
#define SD_OTHER_PREFETCH_ENABLED 0
#endif
#if SD_N64_STREAM_ENABLED && OPTION_SD_ROM_WRITE_FAST && defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && defined(__AVR_ATmega2560__)
#define SD_N64_PREFETCH_ENABLED 1
#else
#define SD_N64_PREFETCH_ENABLED 0
#endif
#if SD_OTHER_PREFETCH_ENABLED || SD_N64_PREFETCH_ENABLED
#include "SdRomPairPipeline.h"
typedef void (*SdRomSectorKernel)(const uint8_t*, uint8_t*, uint32_t, SdFastCrcCandidate&);
static void beginSdOtherPrefetch(SdRomPairPipeline& pipeline, const SdRomFastStream& stream,
                                 const SdRomWriteScope& scope, bool ramCrc = false, bool borrowPc = false);
static void writeSdOtherPrefetch(SdRomPairPipeline& pipeline, SdRomFastStream& stream,
                                 SdRomWriteScope& scope, uint32_t nextAddress, bool more,
                                 SdRomReadPair readPair, SdRomPairSum sumMode,
                                 SdRomSectorKernel kernel = nullptr);
static void finishSdOtherPrefetch(SdRomPairPipeline& pipeline, const SdRomFastStream& stream);
#endif
#include "SdCrcAlignedTable.h"
#include "SdLogBulk.h"
#include "SdProgressPanel.h"
#include "SdDumpDirectory.h"
#include "CompactText.h"
#include "BootDumpCursor.h"
#include "IndexedTextDbP55.h"

void getCartInfo_MD() __attribute__((noinline));
void showCartInfo_GB() __attribute__((noinline));
void pcVerificationResult(uint8_t code);
void appendPathAndShowWritingProgress() __attribute__((noinline));
void resetStorageAndAppendPath() __attribute__((noinline));
void blankLineAndWaitForButton() __attribute__((noinline));
void clearAndShowSavingFolder() __attribute__((noinline));
void clearAndShowVerifying() __attribute__((noinline));
void closeAndGreenLed() __attribute__((noinline));
void showVerificationBytesTail() __attribute__((noinline));
void formatFixedHex(char* dest, uint32_t value, uint8_t digits) __attribute__((noinline));
unsigned int checksumSdBlock() __attribute__((noinline));
void getCartInfo_GBA() __attribute__((noinline));
void browseRootFileWithPathAndClear(const __FlashStringHelper* label) __attribute__((noinline));
void appendSelectedFilePath() __attribute__((noinline));
void clearAndRootDirectory() __attribute__((noinline));
void showRomRevision() __attribute__((noinline));
void showSavedToFolder() __attribute__((noinline));
void showSearchingDatabase() __attribute__((noinline));
void showRomNameLine() __attribute__((noinline));
void showVerifyingLineAndUpdate() __attribute__((noinline));
void showChecksumAndUpdate() __attribute__((noinline));
void showEraseLabelAndUpdate() __attribute__((noinline));
void showClockGeneratorMissing() __attribute__((noinline, noreturn));
void setup_GBA() __attribute__((noinline));
void showNoSramError() __attribute__((noinline));
void setup_Snes() __attribute__((noinline));
void blankLineAndUpdate() __attribute__((noinline));
void showWritingFlashAndUpdate() __attribute__((noinline));
void showFileNameAndUpdate() __attribute__((noinline));
void closeAndClearDisplay() __attribute__((noinline));
void showNpEraseWarningP51() __attribute__((noinline));
void showEraseReproWarning() __attribute__((noinline));
void showPathEllipsisAndUpdate() __attribute__((noinline));
void showReproCartSizeMb() __attribute__((noinline));
void showFlashIdAndBlank() __attribute__((noinline));
void showSavingFolderLine() __attribute__((noinline));
void showFatalWriteVerification() __attribute__((noinline, noreturn));
void showFlashErasing() __attribute__((noinline));
void closeBlankAndClear() __attribute__((noinline));
void showInvalidChecksumTail() __attribute__((noinline));
void showUnknownFlashIdAndWait() __attribute__((noinline));
void showTurnOffPowerAndUpdate() __attribute__((noinline));
#if defined(ENABLE_MD) && OPTION_SD_OTHER_FASTCRC
void readROM_MD(SdRomFastStream& stream) __attribute__((noinline));
#else
void readROM_MD() __attribute__((noinline));
#endif
void showRomNameAndSerial() __attribute__((noinline));
void closeAndShowSramWritten() __attribute__((noinline));
void showResettingAndUpdate() __attribute__((noinline));
void showFlashingFileAndUpdate() __attribute__((noinline));
void formatFlashId() __attribute__((noinline));

void readROM_SNES() __attribute__((noinline));
void showVerificationErrorCount(unsigned long errors) __attribute__((noinline));
void readROM_MSX() __attribute__((noinline));
void browseRootFileAndClear() __attribute__((noinline));
void closeAndShowDone() __attribute__((noinline));
void showWritingFilePath() __attribute__((noinline));
void showWritingProgressFilePath() __attribute__((noinline));
void clearAndUpdateDisplay() __attribute__((noinline));
void showDoneAndUpdate() __attribute__((noinline));
void showOkAndUpdate() __attribute__((noinline));
void showOpenFileErrorAndUpdate() __attribute__((noinline));
void showVerifyingAndUpdate() __attribute__((noinline));
void showEraseFailed() __attribute__((noinline, noreturn));
void showErasingAndUpdate() __attribute__((noinline));
void showPressButtonAndUpdate() __attribute__((noinline));
void showVerifiedAndUpdate() __attribute__((noinline));
void showBlankCheckAndUpdate() __attribute__((noinline));
void promptAndResetArduino() __attribute__((noinline, noreturn));
void writeMPK() __attribute__((noinline));
void resetFileBrowserToRoot() __attribute__((noinline));
void showFilePathAndUpdate() __attribute__((noinline));

/******************************************
   Libraries
 *****************************************/

// SD Card
SdFs sd;
FsFile myFile;
#ifdef ENABLE_GLOBAL_LOG
// The global log is used only for physical-SD/standalone operation.  Keeping
// it out of HybridFsFile avoids a second PC file object and preserves RAM for
// the 512-byte ROM transfer cache.
PhysicalFsFile myLog;
#if OPTION_SD_LOG_BULK && OPTION_SD_LOG_INCREMENTAL
static SdLogLastHeader sdLogScanCache;
#endif
bool dont_log = false;
#endif

// AVR Eeprom
#include <EEPROM.h>
// forward declarations for "T" (for non Arduino IDE)
template<class T> int EEPROM_writeAnything(int ee, const T& value);
template<class T> int EEPROM_readAnything(int ee, T& value);

#if defined(PC136_LOCAL_PRESETS) || (defined(HW5) && defined(PC136_READER_BUS) && defined(ENABLE_LCD))
#define PC136_PACKED_FONT
#include "ReaderFont.h"
#endif

// Graphic SPI LCD
#ifdef ENABLE_LCD
#include <U8g2lib.h>
#ifdef PC136_PACKED_FONT
#include "Hw5Lcd.h"
ConnectedReaderDisplay<Hw5Lcd, true> display;
#else
ConnectedReaderDisplay<U8G2_ST7567_OS12864_F_4W_HW_SPI, true> display(U8G2_R2, /* cs=*/12, /* dc=*/11, /* reset=*/10);
#endif
#endif

// Rotary Encoder
#ifdef ENABLE_ROTARY
#include <RotaryEncoder.h>
#define PIN_IN1 18
#define PIN_IN2 19
#ifdef rotate_counter_clockwise
RotaryEncoder encoder(PIN_IN2, PIN_IN1, RotaryEncoder::LatchMode::FOUR3);
#else
RotaryEncoder encoder(PIN_IN1, PIN_IN2, RotaryEncoder::LatchMode::FOUR3);
#endif
int rotaryPos = 0;
#endif

// Choose RGB LED type
#ifdef ENABLE_NEOPIXEL
// Neopixel
#include <Adafruit_NeoPixel.h>
Adafruit_NeoPixel pixels(3, 13, NEO_GRB + NEO_KHZ800);
#endif

typedef enum COLOR_T {
  blue_color,
  red_color,
  purple_color,
  green_color,
  turquoise_color,
  yellow_color,
  white_color,
  black_color,
} color_t;

// Graphic I2C OLED
#ifdef ENABLE_OLED
#ifdef PC136_LOCAL_PRESETS
typedef uint8_t u8g2_uint_t;
typedef int8_t u8g2_int_t;
#else
#include <U8g2lib.h>
#endif
#if defined(HW3)
#include "Hw3Oled.h"
ConnectedReaderDisplay<Hw3Oled, false> display;
#else
ConnectedReaderDisplay<U8G2_SSD1306_128X64_NONAME_F_HW_I2C, false> display(U8G2_R0, /* reset=*/U8X8_PIN_NONE);
#endif
#endif

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED)) && !defined(PC136_PACKED_FONT)
static const uint8_t* const readerFont = u8g2_font_haxrcorp4089_tr;
#endif

extern bool errorLvl;
void rgbLed(byte Color);
void pcVerificationResult(uint8_t code) {
  if (code == 1) {
    errorLvl = 0;
    rgbLed(green_color);
  } else if (code == 2) {
    errorLvl = 2;
    rgbLed(yellow_color);
  } else {
    errorLvl = 1;
    rgbLed(red_color);
  }
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
  display.advanceDisplayRow();
  if (code == 1) display.print(F("PC verify: OK"));
  else if (code == 2) display.print(F("PC verify: no DB"));
  else display.print(F("PC verify: ERROR"));
  display.updateDisplay();
#else
  (void)code;
#endif
}

// Etherkit Clock Generator
#include "ReaderClock.h"
ReaderClock clockgen;
static void setFixedClockPlls() __attribute__((noinline));
static void setFixedClockPlls() {
  clockgen.set_pll(SI5351_PLL_FIXED, SI5351_PLLA);
  clockgen.set_pll(SI5351_PLL_FIXED, SI5351_PLLB);
}
bool i2c_found;

// RTC Library
#ifdef ENABLE_RTC
#define _RTC_H
#include "RTClib.h"
#endif

// Clockgen Calibration
#ifdef OPTION_CLOCKGEN_CALIBRATION
#include "FreqCount.h"
#endif

static void signalReaderError();
void _print_FatalError(void) __attribute__((noreturn));
void print_FatalError(const __FlashStringHelper* errorMessage) __attribute__((noreturn));
void print_FatalError(byte errorMessage) __attribute__((noreturn));

/******************************************
  End of inclusions and forward declarations
 *****************************************/

template<class T> int EEPROM_writeAnything(int ee, const T& value) {
  const byte* p = (const byte*)(const void*)&value;
  unsigned int i;
  for (i = 0; i < sizeof(value); i++)
    EEPROM.write(ee++, *p++);
  return i;
}

template<class T> int EEPROM_readAnything(int ee, T& value) {
  byte* p = (byte*)(void*)&value;
  unsigned int i;
  for (i = 0; i < sizeof(value); i++)
    *p++ = EEPROM.read(ee++);
  return i;
}

/******************************************
  Common Strings
 *****************************************/
#define press_button_STR 0
#define sd_error_STR 1
#define reset_STR 2
#define did_not_verify_STR 3
#define _bytes_STR 4
#define error_STR 5
#define create_file_STR 6
#define open_file_STR 7
#define file_too_big_STR 8
#define done_STR 9
#define saving_to_STR 10
#define verifying_STR 11
#define flashing_file_STR 12
#define press_to_change_STR 13
#define right_to_select_STR 14
#define rotate_to_change_STR 15
#define press_to_select_STR 16

// This array holds the most often used strings
constexpr char string_sd_error1[] PROGMEM = "SD Error";
constexpr char string_did_not_verify3[] PROGMEM = "did not verify";
constexpr char string_bytes4[] PROGMEM = " bytes ";
constexpr char string_error5[] PROGMEM = "Error: ";
constexpr char string_create_file6[] PROGMEM = "Can't create file";
constexpr char string_open_file7[] PROGMEM = "Can't open file";
constexpr char string_file_too_big8[] PROGMEM = "File too big";
constexpr char string_done9[] PROGMEM = "Done";
constexpr char string_flashing_file12[] PROGMEM = "Flashing file ";
constexpr char string_press_to_change13[] PROGMEM = "Press left to Change";
constexpr char string_right_to_select14[] PROGMEM = "and right to Select";
constexpr char string_rotate_to_change15[] PROGMEM = "Rotate to Change";
constexpr char string_press_to_select16[] PROGMEM = "Press to Select";

#if defined(ENABLE_SMS) || defined(ENABLE_PCE) || defined(ENABLE_POKE) || defined(ENABLE_LJPRO)
MENU_TABLE(readRomResetMenu, FSTRING_READ_ROM, FSTRING_RESET);
#endif

#if defined(ENABLE_SMS) || defined(ENABLE_VBOY)
MENU_TABLE(saveSizeOperationsMenu, FSTRING_READ_ROM, FSTRING_READ_SAVE, FSTRING_WRITE_SAVE, FSTRING_SET_SIZE, FSTRING_RESET);
#endif

static constexpr const char* const string_table[] PROGMEM = {
  SharedFlashText::textPressButton, string_sd_error1, FSTRING_RESET,
  string_did_not_verify3, string_bytes4, string_error5, string_create_file6,
  string_open_file7, string_file_too_big8, string_done9, SharedFlashText::textSavingTo,
  SharedFlashText::textVerifying, string_flashing_file12, string_press_to_change13,
  string_right_to_select14, string_rotate_to_change15, string_press_to_select16
};

void print_STR(byte string_number, boolean newline) {
  if (newline)
    println_Msg(FS(pgm_read_word(string_table + string_number)));
  else
    print_Msg(FS(pgm_read_word(string_table + string_number)));
}

/******************************************
  Defines
 *****************************************/

// optimization-safe nop delay
#define NOP __asm__ __volatile__("nop\n\t")

// Button timing
#define debounce 20        // ms debounce period to prevent flickering when pressing or releasing the button
#define DCgap 250          // max ms between clicks for a double click event
#define holdTime 2000      // ms hold period: how long to wait for press+hold event
#define longHoldTime 5000  // ms long hold period: how long to wait for press+hold event

/******************************************
   Variables
 *****************************************/
#ifdef ENABLE_ROTARY
// Button debounce
boolean buttonState = HIGH;          // the current reading from the input pin
boolean lastButtonState = HIGH;      // the previous reading from the input pin
unsigned long lastDebounceTime = 0;  // the last time the output pin was toggled
unsigned long debounceDelay = 50;    // the debounce time; increase if the output flickers
#endif

#ifdef ENABLE_OLED
// Independent button state, shared event handling for the two physical inputs.
struct OledButtonState {
  boolean buttonVal;
  boolean buttonLast;
  boolean DCwaiting;
  boolean DConUp;
  boolean singleOK;
  long downTime;
  long upTime;
  boolean ignoreUp;
  boolean waitForUp;
  boolean holdEventPast;
  boolean longholdEventPast;
#ifdef PC136_GROUP_SETUP
  uint8_t check(boolean reading) __attribute__((noinline, section(".text.reader_ui")));
#else
  uint8_t check(boolean reading) __attribute__((noinline));
#endif
};

static OledButtonState oledButton1 = {HIGH, HIGH, false, false, true, -1, -1, false, false, false, false};
static OledButtonState oledButton2 = {HIGH, HIGH, false, false, true, -1, -1, false, false, false, false};
#endif

// Variables for the menu
int choice = 0;
// Temporary array that holds the menu option read out of progmem
char menuOptions[7][20];
boolean ignoreError = 0;

// File browser
#define FILENAME_LENGTH 100
#define FILEPATH_LENGTH 132
#define FILEOPTS_LENGTH 20

char fileName[FILENAME_LENGTH];
char filePath[FILEPATH_LENGTH];
#if defined(ENABLE_NES) || defined(ENABLE_GBX) || defined(ENABLE_SNES)
static char dbSaveTitle[FILENAME_LENGTH - 4];
#endif
byte currPage;
byte lastPage;
byte numPages;
boolean root = 0;
boolean filebrowse = 0;

// Common
// 21 chars for ROM name, one char for termination
char romName[22];
unsigned long sramSize = 0;
int romType = 0;
byte saveType;
word romSize = 0;
word numBanks = 128;
char checksumStr[9];
bool errorLvl = 0;
byte romVersion = 0;
char cartID[5];
unsigned long cartSize;
unsigned int flashid;
char flashid_str[5];
char vendorID[5];
unsigned long fileSize;
unsigned long sramBase;
unsigned long flashBanks;
bool flashX16Mode;
bool flashSwitchLastBits;

// Variable to count errors
unsigned long writeErrors;

void __attribute__((noinline)) setupSnesBusR49() {
  DDRF = 0xFF;
  DDRK = 0xFF;
  DDRL = 0xFF;
  DDRA = 0xFF;
  DDRH |= (1 << 0) | (1 << 3) | (1 << 5) | (1 << 6);
  PORTH |= (1 << 0) | (1 << 5);
  PORTH &= ~((1 << 3) | (1 << 6));
  DDRE |= (1 << 5);
  PORTE &= ~(1 << 5);
  DDRH |= (1 << 1);
  DDRH &= ~(1 << 4);
}

void __attribute__((noinline)) setupSnesTailR49() {
  DDRC = 0x00;
  DDRE |= (1 << 4);
  DDRJ |= (1 << 1);
  DDRJ |= (1 << 0);
}

// SFM and Satellaview use the same 16-cycle bank read sequence.
byte readBankR94_SFM_SV(byte myBank, word myAddress) __attribute__((noinline));
byte readBankR94_SFM_SV(byte myBank, word myAddress) {
  PORTL = myBank;
  PORTF = myAddress & 0xFF;
  PORTK = (myAddress >> 8) & 0xFF;
  __asm__("nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
          "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
          "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t"
          "nop\n\t" "nop\n\t" "nop\n\t" "nop\n\t");
  return PINC;
}

void __attribute__((noinline)) setupSharedBusR49() {
  DDRF = 0xFF;
  DDRK = 0xFF;
  DDRL = 0xFF;
  DDRH |= (1 << 0) | (1 << 1) | (1 << 3) | (1 << 4) | (1 << 5) | (1 << 6);
  DDRJ |= (1 << 0);
  DDRC = 0x00;
}

void __attribute__((noinline)) setUnknownPrefixR49(char* dest) {
  memcpy_P(dest, PSTR("UNKNOWN"), 7);
}

bool __attribute__((noinline)) accessoryWriteOkR48() {
  return READ_STATE32(writeErrors) == 0;
}

// Only menu input. Keep the signed read result (including -1) and poll once per call.
static int __attribute__((noinline,noclone)) readPcMenuByte() {
  return PcConsole.read();
}

static bool __attribute__((noinline,noclone)) pcMenuInputReady() {
  return PcConsole.available() != 0;
}

// Operation mode
CORES mode = CORE_MAX;

//remember folder number to create a new folder for every game
int foldern;
#include "CompactOperations.h"
#include "PackedMessages.h"
// 4 chars for console type, 4 chars for SAVE/ROM, 21 chars for ROM name, 4 chars for folder number, 3 chars for slashes, one char for termination, one char savety
char folder[38];

// Array that holds the data
byte sdBuffer[512];

// Let GCC specialize the reference when all calls target writeErrors.
// Only a mismatch calls this path. Keep the full unsigned counter and
// leave the local MPK header and EEPROM counters in their own routines.
#if defined(ENABLE_GBX) || defined(ENABLE_N64) || (defined(ENABLE_MD) && defined(ENABLE_SNES))
static void __attribute__((noinline)) countVerifyMismatch(unsigned long& count) {
#else
static inline __attribute__((always_inline)) void countVerifyMismatch(unsigned long& count) {
#endif
  ++count;
}

// Reset the caller's entire 32-bit counter, including its high bytes.
#if defined(ENABLE_GBX) || defined(ENABLE_N64) || (defined(ENABLE_MD) && defined(ENABLE_SNES))
static void __attribute__((noinline)) resetVerifyCount(unsigned long& count) {
#else
static inline __attribute__((always_inline)) void resetVerifyCount(unsigned long& count) {
#endif
  count = 0;
}

// Keep decimal menu values separate from literal characters and HEX indices.
static void __attribute__((noinline,noclone)) pcMenuNumber(uint16_t number) {
  PcConsole.print(number);
}

// The save directory search wraps at 32767. Keep the ordinary dump
// increment separate, and only persist the value at the original commit points.
static void __attribute__((noinline,noclone)) storeDumpFolderNumber(const int& number) {
  EEPROM_writeAnything(0, number);
}

#if defined(ENABLE_NES) && (defined(ENABLE_GBX) || defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) nextSaveFolderNumber(int& number) {
#else
static inline __attribute__((always_inline)) void nextSaveFolderNumber(int& number) {
#endif
  number = (number == 32767) ? 0 : number + 1;
}

// Count the modules that share path setup and numeric display code.
// MSX uses the common folder operation and prints three mapper numbers.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_MD) + defined(ENABLE_SNES) + defined(ENABLE_NES) + defined(ENABLE_MSX)) >= 3
#define PC136_UI_FN __attribute__((noinline, noclone))
#else
#define PC136_UI_FN inline __attribute__((always_inline))
#endif
// Pass fixed argument lists to the existing formatter, retaining its length result.
static PC136_UI_FN int formatNumberedName(const char* fmt, int number) {
  return formatText_P(fileName, sizeof(fileName), fmt, number);
}

static PC136_UI_FN int formatRomFolder(const char* fmt, int number) {
  return formatText_P(folder, sizeof(folder), fmt, romName, number);
}

static PC136_UI_FN int formatTextPair(char* out, size_t capacity, const char* fmt, const char* a, const char* b) {
  return formatText_P(out, capacity, fmt, a, b);
}

static PC136_UI_FN bool openNamedFileForRead() {
  return myFile.open(fileName, O_READ);
}

static PC136_UI_FN void enterDumpFolder() {
  sd.mkdir(folder, true);
  sd.chdir(folder);
}

// Decimal output only. Widen unsigned byte/word arguments once inside each helper.
void print_Msg(unsigned long message);
void println_Msg(unsigned long message);
static PC136_UI_FN void printSmallNumber(uint16_t value) {
  print_Msg(static_cast<unsigned long>(value));
}

static PC136_UI_FN void printSmallNumberLine(uint16_t value) {
  println_Msg(static_cast<unsigned long>(value));
}

static PC136_UI_FN void printRomMegabits(uint32_t bytes) {
  print_Msg(bytes * 8 / 1024 / 1024);
}

static PC136_UI_FN void printKibibytes(uint32_t bytes) {
  print_Msg(bytes / 1024);
}

static PC136_UI_FN void printMebibytes(uint32_t bytes) {
  print_Msg(bytes / 1048576);
}
#undef PC136_UI_FN

// Keep the file object and buffer address at one call site in larger builds.
// Always query the open handle. A short read, EOF or partial write is observable.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_MD) + defined(ENABLE_SNES) + defined(ENABLE_NES)) >= 2
#define PC136_FILE_FN __attribute__((noinline, noclone))
#else
#define PC136_FILE_FN inline __attribute__((always_inline))
#endif
static PC136_FILE_FN int readCurrentFileByte() {
  return myFile.read();
}

static PC136_FILE_FN uint32_t currentFileLength() {
  return myFile.fileSize();
}

static PC136_FILE_FN int readIntoSdBuffer(size_t count) {
  return myFile.read(sdBuffer, count);
}

static PC136_FILE_FN size_t writeFromSdBuffer(size_t count) {
  return myFile.write(sdBuffer, count);
}
#undef PC136_FILE_FN

// Preserve Print overloads and order. Keep single-caller log writes inline
// when neither a second save log nor a multi-field report is compiled.
#if defined(ENABLE_NES) || defined(ENABLE_NGP) || (defined(ENABLE_N64) && defined(OPTION_N64_SAVESUMMARY))
#define PC136_REPORT_FN __attribute__((noinline, noclone))
#else
#define PC136_REPORT_FN inline __attribute__((always_inline))
#endif
static PC136_REPORT_FN void writeDumpField(const __FlashStringHelper* label, const char* value) {
  myFile.print(label);
  myFile.println(value);
}
#undef PC136_REPORT_FN

// Both callers can reuse their live file and formatting registers.
static inline __attribute__((always_inline)) void writeDumpSizeLine(uint32_t bytes) {
  myFile.print(FS(SharedFlashText::textSaveSizeLabel));
  myFile.print(bytes);
  myFile.println(FS(SharedFlashText::textBytes));
}

// soft reset Arduino: jumps to 0
// using the watchdog timer would be more elegant but some Mega2560 bootloaders are buggy with it
void resetArduino(void) __attribute__((noreturn));
void resetArduino(void) {
#ifdef PC_MENU
  if (PcLink::connected()) {
    // The host keeps COM open and waits for the boot-rate HELLO.
    pcPrintlnFlash(UI_TEXT("[+] Reset"));
    shortDelayMs(150);
  }
#endif
  standaloneSuppressNextBoot();
  asm volatile("jmp 0");
  __builtin_unreachable();
}

// Progressbar
void draw_progressbar(uint32_t processedsize, uint32_t totalsize, bool reportToPc);
void draw_progressbar(uint32_t processed, uint32_t total, bool reportToPc, bool sparsePanel);
static void updateDisplay(bool waitForSerial, bool refreshPanel);
void blinkLEDLocal();

// used by MD and NES modules
byte eepbit[8];
byte eeptemp;

// Array to hold iNES header
byte iNES_HEADER[16];
//ID 0-3
//ROM_size 4
//VROM_size 5
//ROM_type 6
//ROM_type2 7
//ROM_type3 8
//Upper_ROM_VROM_size 9
//RAM_size 10
//VRAM_size 11
//TV_system 12
//VS_hardware 13
//reserved 14, 15

//******************************************
// CRC32
//******************************************
// One 16-entry reflected CRC32 nibble table, used twice for the full byte contribution.
static const uint32_t crc32Nibble[] PROGMEM = {
  0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4, 0x4DB26158, 0x5005713C,
  0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C, 0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C
};

static uint32_t __attribute__((noinline)) crc32UpdateByte(uint32_t crc, uint8_t value) {
  const uint8_t index = uint8_t(crc ^ value);
  const uint32_t low = pgm_read_dword(crc32Nibble + (index & 15));
  return (crc >> 8) ^ (low >> 4) ^ pgm_read_dword(crc32Nibble + ((uint8_t(low) ^ (index >> 4)) & 15));
}

// Defined as a macros, as compiler disregards inlining requests and these are
// performance-critical functions.
#define UPDATE_CRC(crc, ch) \
  do { \
    (crc) = crc32UpdateByte((crc), (ch)); \
  } while (0)

uint32_t updateCRC(const byte* buffer, size_t length, uint32_t crc) {
  for (size_t c = 0; c < length; c++) {
    UPDATE_CRC(crc, buffer[c]);
  }
  return crc;
}

uint32_t calculateCRC(const byte* buffer, size_t length) {
  uint32_t crc = 0xFFFFFFFF;
  crc = updateCRC(buffer, length, crc);
  return ~crc;
}

// Keep the small nibble routine for short/header and remote CRC users.
// Long physical-file CRC passes reuse the full table already in PcStorage.
// Select RAM/Flash outside the byte loop. Flash fallback is the upstream
// single-lookup algorithm, even when a 1024-byte RAM copy cannot be allocated.
template <bool Ram>
static inline __attribute__((always_inline)) uint32_t crc32TableByte(
    uint32_t crc, uint8_t value, const uint32_t* table) {
  const uint8_t index = uint8_t(crc) ^ value;
  return (crc >> 8) ^ (Ram ? table[index] : pgm_read_dword(table + index));
}

static uint32_t updatePhysicalCRC(const byte* buffer, size_t length, uint32_t crc,
                                  const uint32_t* ramTable, const uint32_t* flashTable) {
  const byte* end = buffer + length;
  if (ramTable) {
    return sdCrc32RamUpdate(buffer, length, crc, ramTable);
  } else if (flashTable) {
    while (buffer != end) crc = crc32TableByte<false>(crc, *buffer++, flashTable);
  } else {
    return updateCRC(buffer, length, crc);
  }
  return crc;
}

#if SD_STREAM_FASTCRC_ENABLED
// GBA and SNES share the existing Flash CRC kernel and table; the GBA
// send/prefetch fusion is deliberately left unchanged.
static inline uint32_t sdFastCrcUpdate512(const uint8_t* data, uint32_t raw,
                                         const uint32_t* table) {
#if defined(__AVR_ATmega2560__)
  return gbaSdFastCrcFlash512(data, raw, table);
#else
  return updatePhysicalCRC(data, 512, raw, nullptr, table);
#endif
}
#if (defined(ENABLE_SNES) && OPTION_SNES_SD_FASTCRC) || ((defined(ENABLE_GBX) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST)) && OPTION_SD_OTHER_FASTCRC)
static inline uint32_t sdFastCrcSumUpdate512(const uint8_t* data, uint32_t raw,
                                            uint16_t& sum) {
  const uint32_t* table = PcLink::crc32FlashTable();
#if defined(__AVR_ATmega2560__)
  return sdFastCrcSumFlash512(data, raw, table, &sum);
#else
  sum = 0;
  for (uint16_t i = 0; i < 512; ++i) sum += data[i];
  return sdFastCrcUpdate512(data, raw, table);
#endif
}
#endif
#endif

uint32_t calculateCRC(FsFile& infile) {
  // Preserve the existing remote/short CRC algorithm and PC transport.
  if (infile.isPc()) {
    int32_t byte_count;
    uint32_t crc = 0xFFFFFFFF;
    while ((byte_count = infile.read(sdBuffer, sizeof(sdBuffer))) > 0)
      crc = updateCRC(sdBuffer, byte_count, crc);
    return ~crc;
  }

  const bool profile = OPTION_VERBOSE_PROFILE && PcLink::connected();
  const uint32_t passStarted = profile ? micros() : 0;
  const uint32_t size = infile.fileSize();
  const uint32_t position = infile.curPosition();
  if (position > size) {
    infile.close();
    print_FatalError(UI_TEXT("SD CRC32 invalid position"));
  }

  bool restoreSharedSpi = false;
#if defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_DEDICATED_SPI
  // The standard HW3 OLED is I2C. No display or other filesystem access
  // occurs inside the full readback loop. Preserve the original SPI clock.
  if (!sd.physicalDedicatedSpi())
    restoreSharedSpi = sd.setPhysicalDedicatedSpi(true);
#endif
  const bool dedicated = sd.physicalDedicatedSpi();
  void* ramAllocation = nullptr;
  uint32_t* ramTable;
#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
  SdCrcAlignmentReport alignment = {-32768, -32768, 0};
  if (dedicated) ramTable = PcLink::acquireSdCrc32AlignedRamTable(ramAllocation, alignment);
  else
#endif
  {
    ramTable = PcLink::acquireSdCrc32RamTable();
    ramAllocation = ramTable;
  }
  const uint32_t* flashTable = ramTable ? nullptr : PcLink::crc32FlashTable();
  sdHostCrcTable(ramTable != nullptr);
  const bool usedRam = ramTable != nullptr;
  sd.beginPhysicalCrcPipeline(ramTable);
  const SdCrcReadResult result = readSdCrc32(infile, sdBuffer, sizeof(sdBuffer),
      size - position, profile,
      [ramTable, flashTable](const uint8_t* data, size_t length, uint32_t crc) {
#if SPI_DRIVER_SELECT == 3
        if (sd.takePhysicalCrcPipeline(data, length, crc)) return crc;
#endif
        return updatePhysicalCRC(data, length, crc, ramTable, flashTable);
      },
      []() -> uint32_t { return micros(); }
#if SPI_DRIVER_SELECT == 3
      , [](uint8_t* dst, size_t count, uint32_t crc) {
        sd.preparePhysicalCrcPipeline(dst, count, crc);
      }
#endif
      );
  uint32_t alignedBlocks = 0;
  uint8_t spiCode = 255;
  const uint32_t fusedBlocks = sd.endPhysicalCrcPipeline(&alignedBlocks, &spiCode);
#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
  const uint16_t tableLow = ramTable ? uint8_t(reinterpret_cast<uintptr_t>(ramTable)) : 256;
#endif
  if (ramAllocation) free(ramAllocation);

  // Stop the dedicated read transaction and restore the bus before any
  // display/log/database operation, even when the file read failed.
  const bool restored = !restoreSharedSpi || sd.setPhysicalDedicatedSpi(false);
  if (profile) {
    const uint32_t elapsed = micros() - passStarted;
    pcPrintSdMetric(F("[SD CRC32 profile] dedicated="), dedicated);
    pcPrintFlash(UI_TEXT(" table=")); PcConsole.print(usedRam ? SD_SHARED_FLASH(ramName) : SD_SHARED_FLASH(flashName));
    pcPrintSdMetric(SD_SHARED_FLASH(bytes), result.bytes);
    pcPrintSdMetric(SD_SHARED_FLASH(readUs), result.readUs);
    pcPrintSdMetric(F(" crc_us="), result.crcUs);
    pcPrintSdMetric(SD_SHARED_FLASH(elapsedUs), elapsed);
    pcPrintSdMetric(F(" complete="), result.complete);
    pcPrintSdMetric(F(" restored="), restored);
    pcPrintFlash(UI_TEXT(" rx="));
#if SPI_DRIVER_SELECT == 3
    PcConsole.print(fusedBlocks ? F("FUSED") : F("EXT-C"));
#else
    pcPrintFlash(UI_TEXT("SDFAT"));
#endif
    pcPrintSdMetric(SD_SHARED_FLASH(fusedBlocks), fusedBlocks);
#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
    pcPrintSdMetric(F(" aligned_blocks="), alignedBlocks);
#endif
    pcPrintSdMetric(F(" fallback_bytes="), result.bytes - fusedBlocks * 512UL);
#if defined(__AVR__) && defined(__AVR_HAVE_MUL__) && OPTION_SD_CRC32_AVR_ASM
    pcPrintFlash(UI_TEXT(" engine=")); PcConsole.println(usedRam ? F("AVR4") : SD_SHARED_FLASH(flashName));
#else
    pcPrintFlash(UI_TEXT(" engine=")); PcConsole.println(usedRam ? F("C") : SD_SHARED_FLASH(flashName));
#endif
#if SPI_DRIVER_SELECT == 3 && defined(HW3) && !defined(ENABLE_LCD) && OPTION_SD_CRC32_PIPELINE && OPTION_SD_CRC32_FUSED_ALIGNED
    pcPrintSdMetric(F("[SD CRC32 alignment] status="), alignment.status);
    pcPrintFlash(UI_TEXT(" gap_before=")); PcConsole.print(alignment.before);
    pcPrintFlash(UI_TEXT(" gap_after=")); PcConsole.print(alignment.after);
    pcPrintSdMetric(F(" table_lo="), tableLow);
    pcPrintSdMetricLine(F(" spi_code="), spiCode);
#endif
  }
  if (!restored || !result.complete) {
    infile.close();
    // A failed/incomplete read is never passed to the database as a CRC.
    print_FatalError(restored ? F("SD CRC32 read incomplete") : F("SD CRC32 SPI restore failed"));
  }
  return result.crc;
}

// Calculate rom's CRC32 from SD
uint32_t calculateCRC(char* fileName, char* folder, unsigned long offset) {
  FsFile infile;
  uint32_t result;

  sd.chdir(folder);
  if (infile.open(fileName, O_READ)) {
    if (!infile.seek(offset) && !infile.isPc()) {
      infile.close();
      print_FatalError(UI_TEXT("SD CRC32 seek failed"));
    }
    result = calculateCRC(infile);
    infile.close();
    return result;
  } else {
    clearAndPrintFlash(F("File "));
    //print_Msg(folder);
    //print_Msg(FS(SharedFlashText::pathSeparator));
    //print_Msg(fileName);
    print_FatalError(FS(SharedFlashText::textClockGeneratorNotFound + sizeof("Clock Generator") - 1));
    return 0;
  }
}

/******************************************
   CRC Functions for Atari, Fairchild, Ody2, Arc, etc. modules
 *****************************************/
#if (defined(ENABLE_ODY2) || defined(ENABLE_ARC) || defined(ENABLE_FAIRCHILD) || defined(ENABLE_MSX) || defined(ENABLE_POKE) || defined(ENABLE_2600) || defined(ENABLE_7800) || defined(ENABLE_C64) || defined(ENABLE_VECTREX) || defined(ENABLE_NES) || defined(ENABLE_LYNX) || defined(ENABLE_ATARI8) || defined(ENABLE_BALLY) || defined(ENABLE_LEAP) || defined(ENABLE_LJ) || defined(ENABLE_LJPRO) || defined(ENABLE_PV1000) || defined(ENABLE_PYUUTA) || defined(ENABLE_RCA) || defined(ENABLE_TI99) || defined(ENABLE_TRS80) || defined(ENABLE_VIC20) || defined(ENABLE_VSMILE) || defined(ENABLE_CPS3))

void printCRC(char* checkFile, uint32_t* crcCopy, unsigned long offset, char* directory = folder) {
  uint32_t crc = calculateCRC(checkFile, directory, offset);
  char tempCRC[9];

  if (crcCopy != NULL) {
    *crcCopy = crc;
  }

  formatFixedHex(tempCRC, crc, 8);
  print_Msg(UI_TEXT("CRC: "));
  println_Msg(tempCRC);
  display_Update();
}
#endif

//******************************************
// Functions for CRC32 database
//******************************************
//Skip line
void skip_line(FsFile* readfile) {
  while (readfile->available()) {
    if (readfile->read() == '\r') {
      readfile->read();  // dispose LF following CR
      break;
    }
  }
}

//Get line from file
void get_line(char* str_buf, FsFile* readfile, uint8_t maxi) {
  int read_len;

  // Status LED on
  statusLED(true);

  read_len = readfile->read(str_buf, maxi - 1);

  for (int i = 0; i < read_len; i++) {
    //if end of file or newline found, execute command
    if (str_buf[i] == '\r') {
      str_buf[i] = 0;
      readfile->seekCur(i - read_len + 2);  // +2 to skip over \n because \r\n
      return;
    }
  }
  str_buf[maxi - 1] = 0;
  // EOL was not found, keep looking (slower)
  skip_line(readfile);
}

// The text report belongs to myFile. Keep its Flash-string overload and CRLF.
#if defined(ENABLE_NGP) && defined(ENABLE_NES)
static void __attribute__((noinline,noclone)) writeReportLine(const __FlashStringHelper* text) {
#else
static inline __attribute__((always_inline)) void writeReportLine(const __FlashStringHelper* text) {
#endif
  myFile.println(text);
}

// Only use these for the current file. Other handles (including database
// selection dialogs) must continue to use their own file and position.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_SNES)) >= 2
#define PC136_DB_FN __attribute__((noinline,noclone))
#else
#define PC136_DB_FN inline __attribute__((always_inline))
#endif
static PC136_DB_FN int availableInCurrentFile() {
  return myFile.available();
}

static PC136_DB_FN void skipCurrentDbLine() {
  skip_line(&myFile);
}

static PC136_DB_FN void readCurrentDbLine(char* dest, uint8_t capacity) {
  get_line(dest, &myFile, capacity);
}
#undef PC136_DB_FN

// Only the low two or four hexadecimal digits are requested at these sites.
// Keep the same uppercase formatter, leading zeroes and terminating NUL.
#if defined(ENABLE_GBX) && (defined(ENABLE_WS) || defined(ENABLE_NGP) || defined(ENABLE_SNES))
static void __attribute__((noinline,noclone)) formatByteHex(char* dest, uint8_t value) {
#else
static inline __attribute__((always_inline)) void formatByteHex(char* dest, uint8_t value) {
#endif
  formatFixedHex(dest, value, 2);
}

#if (defined(ENABLE_GBX) + defined(ENABLE_SNES) + defined(ENABLE_WS) + defined(ENABLE_MD)) >= 2
static void __attribute__((noinline,noclone)) formatWordHex(char* dest, uint16_t value) {
#else
static inline __attribute__((always_inline)) void formatWordHex(char* dest, uint16_t value) {
#endif
  formatFixedHex(dest, value, 4);
}

// Leave the original zero-offset decisions with each caller. In particular,
// SFM verification always seeks, and readFLASH_GBA uses an absolute offset.
#if defined(ENABLE_GBX) && defined(ENABLE_SFM)
static void __attribute__((noinline,noclone)) seekCurrentRelative(int32_t offset) {
#else
static inline __attribute__((always_inline)) void seekCurrentRelative(int32_t offset) {
#endif
  myFile.seekCur(offset);
}

#if defined(ENABLE_GBX) && defined(ENABLE_SNES) && defined(ENABLE_NES)
static uint32_t __attribute__((noinline,noclone)) currentFilePosition() {
#else
static inline __attribute__((always_inline)) uint32_t currentFilePosition() {
#endif
  return myFile.curPosition();
}

void rewind_line(FsFile& readfile, byte count = 1, uint32_t floor = 0) {
  uint32_t position = readfile.curPosition();
  // To seek one line back, this code must step over the first newline it finds
  // in order to exit the current line and enter the end of the previous one.
  // Convert <count> from how-many-lines-back into how-many-newlines-to-look-for
  // by incrementing it by 1.
  count++;
  for (byte count_newline = 0; count_newline < count; count_newline++) {
    // Go to the strictly previous '\n', or file start.
    while (position > floor) {
      // Seek back first (keeping position updated)...
      position--;
      readfile.seekCur(-1);
      // ...and check current byte second.
      // Note: this code assumed all files use ASCII with DOS-style newlines
      // so \n is encountered first when seeking backwards.
      if (readfile.peek() == '\n')
        break;
    }
  }
  // If not at file start, the current character is the '\n' just before the
  // desired line, so advance by one.
  if (position > floor)
    readfile.seekCur(1);
}

#ifdef ENABLE_NES
// NES database records store the 16-byte header as 32 ASCII hex digits.
// Decode pairs directly rather than pulling in scanf's general parser.
static uint8_t nesHexDigit(char c) {
  uint8_t digit = static_cast<uint8_t>(c - '0');
  if (digit < 10) return digit;
  digit = static_cast<uint8_t>((static_cast<uint8_t>(c) | 0x20) - 'a');
  return digit < 6 ? digit + 10 : 0xFF;
}

static void decodeNesHeader(const char* input, uint8_t* output) __attribute__((noinline));
static void decodeNesHeader(const char* input, uint8_t* output) {
  for (uint8_t i = 0; i < 16; ++i) {
    const uint8_t high = nesHexDigit(input[0]);
    const uint8_t low = nesHexDigit(input[1]);
    output[i] = high < 16 && low < 16 ? (high << 4) | low : 0;
    input += 2;
  }
}
#endif

// All physical SD checksum searches require the indexed text format.
// Plain text remains valid for manual-only cartridge lists and the
// PC virtual filesystem, which keeps its existing protocol.
static uint32_t indexedTextStartP55(FsFile& file, bool required = false) {
  if (file.isPc()) return 0;
  TextDbIndexP55 index;
  const TextDbStateP55 state = index.read(file);
  if (state == TXTDB_BROKEN || (required && state != TXTDB_VALID))
    print_FatalError(UI_TEXT("DB index invalid"));
  return state == TXTDB_VALID ? index.start : 0;
}
static void __attribute__((noinline)) seekIndexedTextP55(FsFile& file,
    bool secondary, const char* key, const char* alt, bool* unique, bool replayLast) {
  TextDbIndexP55 index;
  if (index.read(file) != TXTDB_VALID ||
      !index.seek(file, secondary, key, alt, unique, replayLast))
    print_FatalError(UI_TEXT("DB index invalid"));
}
static void seekDbRecordFast(FsFile& file, uint8_t field, const char* key) {
  if (file.isPc()) {
    // Preserve the existing host query and fallback protocol.
    if (!file.findRecord(field, key)) file.seekSet(0);
  } else {
    seekIndexedTextP55(file, field != 0, key, nullptr, nullptr, false);
  }
}

// Connected SD verification only: console packets are ordered and flushed by
// PcSerial; display/SD operations remain synchronous. Preserve offline pacing.
static bool sdVerifyFastDisplay() {
#if OPTION_SD_VERIFY_NO_SERIAL_DELAY
  return PcLink::connected() && !PcLink::usingPcStorage();
#else
  return false;
#endif
}
static void updateSdVerifyDisplay() {
  updateDisplay(!sdVerifyFastDisplay(), true);
}

// Only a previous positive cartridge identification makes a full CRC miss
// actionable. Unidentified carts, missing DBs and PC storage stay separate.
#ifdef ENABLE_NES
static bool identifiedNesDump();
#endif
#ifdef ENABLE_N64
static bool identifiedN64Dump();
#endif
static bool identifiedRomDump() {
#ifdef ENABLE_NES
  if (mode == CORE_NES) return identifiedNesDump();
#endif
#ifdef ENABLE_GBX
  if (mode == CORE_GBA) return dbSaveTitle[0] != 0;
#endif
#ifdef ENABLE_SNES
  if (mode == CORE_SNES) return dbSaveTitle[0] != 0;
#endif
#ifdef ENABLE_N64
  if (mode == CORE_N64_CART) return identifiedN64Dump();
#endif
  return false;
}

// Calculate CRC32 if needed and compare it to CRC read from database
#if SD_STREAM_FASTCRC_ENABLED
boolean compareCRCWithSource(const char* database, uint32_t crc32sum, boolean renamerom, int offset,
                             bool supplied) {
#else
boolean compareCRC(const char* database, uint32_t crc32sum, boolean renamerom, int offset) {
#endif
  // The host computes CRC and searches its local database when the completed
  // file is closed. Never read the dumped ROM or database back over USB.
  if (PcLink::usingPcStorage()) return true;
  char crcStr[9];
  print_Msg(UI_TEXT("CRC32... "));
  updateSdVerifyDisplay();

#if SD_STREAM_FASTCRC_ENABLED
  if (!supplied) {
#else
  if (crc32sum == 0) {
#endif
    //go to root
    resetStorageDirectory();
    // Calculate CRC32
    const uint32_t crcStarted = sdHostPhaseStart();
    formatFixedHex(crcStr, calculateCRC(fileName, folder, offset), 8);
    sdHostPhaseEnd(crcStarted, false);
  } else {
    // Convert precalculated crc to string
    formatFixedHex(crcStr, ~crc32sum, 8);
  }
  // Time the post-CRC stages without printing diagnostics until completion.
  const bool tailProfile = OPTION_VERBOSE_PROFILE && PcLink::connected();
  const uint32_t tailStart = tailProfile ? micros() : 0;
  // Print checksum
  print_Msg(crcStr);
  updateSdVerifyDisplay();
  const uint32_t tailDisplay = tailProfile ? micros() : 0;

  //Search for CRC32 in file
  char gamename[96];
  char crc_search[9];

  //go to root
  resetStorageDirectory();
  const uint32_t tailRoot = tailProfile ? micros() : 0;
  const uint32_t dbStarted = sdHostPhaseStart();
  if (myFile.open(database, O_READ)) {
    seekDbRecordFast(myFile, 0, crcStr);
    //Search for same CRC in list
    while (availableInCurrentFile()) {
      //Read 2 lines (game name and CRC)
      readCurrentDbLine(gamename, sizeof(gamename));
      readCurrentDbLine(crc_search, sizeof(crc_search));
      skipCurrentDbLine();  //Skip every 3rd line

      //if checksum search successful, rename the file and end search
      if (strcmp(crc_search, crcStr) == 0) {
        sdHostPhaseEnd(dbStarted, true);
        const uint32_t tailMatch = tailProfile ? micros() : 0;

#ifdef ENABLE_NES
        if ((mode == CORE_NES) && (offset != 0)) {
          // Rewind to iNES Header
          seekCurrentRelative(-36);

          char iNES_STR[33];
          // Read iNES header
          readCurrentDbLine(iNES_STR, 33);

          // Convert "4E4553" to (0x4E, 0x45, 0x53)
          decodeNesHeader(iNES_STR, iNES_HEADER);
          //Skip CRLF
          seekCurrentRelative(4);
        }
#endif  // ENABLE_NES

        // Close the file:
        closeCurrentFile();

        //Write iNES header
#ifdef ENABLE_NES
        if ((mode == CORE_NES) && (offset != 0)) {
          // Write iNES header
          sd.chdir(folder);
          if (!myFile.open(fileName, O_RDWR)) {
            fatalSdError();
          }
          if (myFile.write(iNES_HEADER, sizeof(iNES_HEADER)) != sizeof(iNES_HEADER))
            fatalSdError();
          closeCurrentFile();
        }
#endif  // ENABLE_NES
        const uint32_t tailClosed = tailProfile ? micros() : 0;
        print_Msg(UI_TEXT(" -> "));
#ifdef ENABLE_NES
        // The NES menu renders the title and final prompt together.
        if (mode == CORE_NES) updateDisplay(false, false);
        else
#endif
          updateSdVerifyDisplay();
        const uint32_t tailArrow = tailProfile ? micros() : 0;
        uint32_t tailName = tailArrow;

        if (renamerom) {
          println_Msg(gamename);
          tailName = tailProfile ? micros() : 0;

          // Rename file to database name
          sd.chdir(folder);
          if (!sdVerifyFastDisplay()
#ifdef ENABLE_NES
              && mode != CORE_NES
#endif
              ) shortDelayMs(100);
          if (openNamedFileForRead()) {
            if (!myFile.rename(gamename) && strcasecmp(fileName, gamename) != 0) sdHostError();
            // Close the file:
            closeCurrentFile();
          } else sdHostError();
        } else {
          printOkLine();
        }
        standaloneVerified();
        if (tailProfile) {
          const uint32_t tailEnd = micros();
          pcPrintSdMetric(F("[SD CRC tail us] display="), tailDisplay - tailStart);
          pcPrintSdMetric(F(" root="), tailRoot - tailDisplay);
          pcPrintSdMetric(F(" lookup="), tailMatch - tailRoot);
          pcPrintSdMetric(F(" db_close_header="), tailClosed - tailMatch);
          pcPrintSdMetric(F(" arrow_display="), tailArrow - tailClosed);
          pcPrintSdMetric(F(" name_emit="), tailName - tailArrow);
          pcPrintSdMetric(F(" rename_finish="), tailEnd - tailName);
          pcPrintSdMetricLine(F(" total="), tailEnd - tailStart);
        }
        return 1;
        break;
      }
    }
    sdHostPhaseEnd(dbStarted, true);
    // The DB opened and no revision matched. Keep this before wait() or
    // sdHostFinish(), which consume the current numbered dump directory.
    if (identifiedRomDump()) sd.dumpError();
    println_Msg(UI_TEXT(" -> Not found"));
    signalReaderError();
    return 0;
  } else {
    sdHostPhaseEnd(dbStarted, true);
    println_Msg(UI_TEXT(" -> Error"));
    println_Msg(UI_TEXT("Database missing"));
    signalReaderError();
    return 0;
  }
  return 0;
}

#if SD_STREAM_FASTCRC_ENABLED
// Legacy callers retain the raw-zero sentinel. FASTCRC uses the explicit
// source flag, including the valid raw CRC value zero (final FFFFFFFF).
boolean compareCRC(const char* database, uint32_t crc32sum, boolean renamerom, int offset) {
  return compareCRCWithSource(database, crc32sum, renamerom, offset, crc32sum != 0);
}
#endif

//******************************************
// Math Functions
//******************************************
#if (defined(ENABLE_NES) || defined(ENABLE_MSX) || defined(ENABLE_GBX) || defined(ENABLE_TRS80) || defined(ENABLE_JAGUAR))
int __attribute__((noinline)) int_pow(int base, int exp) {  // Power for int
  // All normal cartridge capacity calls use base two. Keep the generic
  // path for other bases and negative exponents.
  if (base == 2 && exp >= 0)
    return exp < 16 ? int(uint16_t(1) << exp) : 0;
  int result = 1;
  while (exp) {
    if (exp & 1)
      result *= base;
    exp /= 2;
    base *= base;
  }
  return result;
}
#endif

// Header sizes are unsigned words; repeated doubling wraps to zero after 16 steps.
#if defined(ENABLE_SNES)
static const char zeroHeaderChecksum[] PROGMEM = "0000";
static bool __attribute__((noinline)) headerChecksumAllowsDatabase() {
  return strcmp_P(checksumStr, zeroHeaderChecksum) != 0 && strcmp_P(checksumStr, PSTR("FFFF")) != 0;
}
static word __attribute__((noinline)) headerRomSizeFromExponent(byte exponent) {
  return exponent < 16 ? (word(1) << exponent) : 0;
}
#endif

static const char shvcCodePrefix[] PROGMEM = "SHVC-";
static const char forbiddenFileNameChars[] PROGMEM = "\\/:*?\"<>|";

#if defined(ENABLE_NES) || defined(ENABLE_GBX) || defined(ENABLE_SNES)
void setDbSaveTitle(const char* input) {
  size_t length = strlen(input);
  if (length >= 4 && (!strcasecmp(input + length - 4, ".nes") || !strcasecmp(input + length - 4, ".gba") || !strcasecmp(input + length - 4, ".sfc") || !strcasecmp(input + length - 4, ".smc")))
    length -= 4;
  if (length >= sizeof(dbSaveTitle)) {
    length = sizeof(dbSaveTitle) - 1;
    while ((static_cast<uint8_t>(input[length]) & 0xC0) == 0x80)
      --length;
  }
  static_assert(sizeof(dbSaveTitle) <= 256, "Save-title cursor must cover the buffer");
  uint8_t titleLength = static_cast<uint8_t>(length);
  for (uint8_t i = 0; i < titleLength; ++i) {
    char c = input[i];
    dbSaveTitle[i] = (static_cast<uint8_t>(c) < 32 || strchr_P(forbiddenFileNameChars, c)) ? '_' : c;
  }
  while (titleLength && (dbSaveTitle[titleLength - 1] == ' ' || dbSaveTitle[titleLength - 1] == '.'))
    --titleLength;
  dbSaveTitle[titleLength] = '\0';
}
#endif

#ifdef PC_MENU
static void reportControlMode(const __FlashStringHelper* mode) {
  pcPrintFlash(F("[Control] "));
  pcPrintlnFlash(mode);
}
#endif

static void setOutputFileName(const char* title, const char* suffix) {
  formatTextPair(fileName, FILENAME_LENGTH, PSTR("%s.%s"), title, suffix);
}

#if defined(ENABLE_GBX) || defined(ENABLE_SNES)
void createDbSaveFolder(const char* system, const char* suffix) {
  const char* title = *dbSaveTitle ? dbSaveTitle : romName;
  setOutputFileName(title, suffix);
  changeToStorageRoot();
  loadDumpFolderNumber();
  if (foldern < 0)
    foldern = 0;
  for (uint8_t attempt = 0; attempt < 100; ++attempt) {
    formatText_P(filePath, FILEPATH_LENGTH, PSTR("%s/SAVE/%s/%d"), system, romName, foldern);
    const bool available = !sd.exists(filePath);
    if (available && (!sd.mkdir(filePath, true) || !sd.chdir(filePath)))
      break;
    nextSaveFolderNumber(foldern);
    if (available) {
      storeDumpFolderNumber(foldern);
      return;
    }
  }
  fatalSdError();
}

static void __attribute__((noinline)) finishDbSaveLog(uint32_t startedAt) {
  if (!openNamedFileForRead()) {
    print_Error(UI_SHARED(textCannotReadSavedFileForCRC32));
    return;
  }
  const uint32_t size = currentFileLength();
  uint32_t remaining = size;
  uint32_t crc = 0xFFFFFFFF;
  while (remaining) {
    const size_t wanted = remaining > sizeof(sdBuffer) ? sizeof(sdBuffer) : remaining;
    const int count = readIntoSdBuffer(wanted);
    if (count <= 0) {
      closeCurrentFile();
      print_Error(UI_SHARED(textCannotReadSavedFileForCRC32));
      return;
    }
    crc = updateCRC(sdBuffer, count, crc);
    remaining -= count;
  }
  closeCurrentFile();
  if (!size) {
    print_Error(UI_TEXT("Empty save file"));
    return;
  }
  char crcText[9];
  formatFixedHex(crcText, ~crc, 8);
  print_Msg(UI_SHARED(textSaveCRC32));
  println_Msg(crcText);
  display_Update();

  char* extension = strrchr(fileName, '.');
  if (!extension)
    return;
  strcpy(extension, ".txt");
  if (!openNamedOutputFile()) {
    print_Error(UI_TEXT("Cannot create save TXT"));
    return;
  }
  writeDumpSizeLine(size);
  writeDumpField(FS(SharedFlashText::textSaveCRC32), crcText);
  const uint32_t finishedAt = PcLink::hostTime();
  PcLink::writeDumpTimestamp(myFile, FS(SharedFlashText::textDumpStarted), startedAt);
  PcLink::writeDumpTimestamp(myFile, FS(SharedFlashText::textDumpFinished), finishedAt);
#ifdef ENABLE_GLOBAL_LOG
  if (loggingEnabled && !PcLink::usingPcStorage() && myLog) {
    PcLink::writeDumpTimestamp(myLog, F("Save dump started: "), startedAt);
    PcLink::writeDumpTimestamp(myLog, F("Save dump finished: "), finishedAt);
    myLog.flush();
  }
#endif
  closeCurrentFile();
}

void showDbSaveFolder(const __FlashStringHelper* label) {
  print_Msg(label);
  print_Msg(filePath);
  printLineAndRefresh(UI_SHARED(pathEllipsis));
}
#endif

#ifdef ENABLE_GLOBAL_LOG
static void logRomDumpStart() {
  if (loggingEnabled && !PcLink::usingPcStorage() && myLog)
    PcLink::writeDumpTimestamp(myLog, FS(SharedFlashText::textDumpStarted), PcLink::hostTime());
}
#endif

void createFolder(const char* system, const char* subfolder, const char* gameName, const char* fileSuffix) {
  setOutputFileName(gameName, fileSuffix);

  // create a new folder for the rom file
  loadDumpFolderNumber();
#if OPTION_SD_ROM_COMMON_SETUP || defined(ENABLE_GLOBAL_LOG)
  const bool romFolder = subfolder && !strcmp(subfolder, "ROM");
#endif
  const int len = subfolder
      ? formatText_P(folder, sizeof(folder), SdSharedFlashText::folderFormat,
                     system, subfolder, gameName, foldern)
      : formatText_P(folder, sizeof(folder), PSTR("%s/%s/%d"), system, gameName, foldern);
  if (len < 0 || len >= (int)sizeof(folder)) fatalSdError();
#ifdef ENABLE_GLOBAL_LOG
  if (romFolder)
    logRomDumpStart();
#endif
#if OPTION_SD_ROM_COMMON_SETUP
  if (romFolder && !PcLink::usingPcStorage()) {
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
    const bool allowDedicated = true;
#else
    const bool allowDedicated = false;
#endif
    if (sdPrepareDumpDirectory(sd, folder, allowDedicated) != SD_DUMP_DIR_OK)
      fatalSdError();
    return;
  }
#endif
  enterDumpFolder();
}

static void advanceDumpFolderNumber() __attribute__((noinline));
static void advanceDumpFolderNumber() {
  ++foldern;
  storeDumpFolderNumber(foldern);
}

// Game Boy Memory and SF Memory share the NP directory. Preserve extension
// case, the order of both directory operations, and the EEPROM update.
static void __attribute__((noinline,noclone)) prepareNpDump(const char* fmt, const char* extension) {
  loadDumpFolderNumber();
  formatNumberedName(fmt, foldern);
  strcat(fileName, extension);
  sd.mkdir("NP", true);
  sd.chdir("NP");
  advanceDumpFolderNumber();
}

void printAndIncrementFolder(bool displayClear, bool fastSdDisplay) {
  // Save location
  if (displayClear) {
    display_Clear();
  }
  showSavingFolderLine();
  if (fastSdDisplay) updateSdVerifyDisplay();
  else display_Update();
  // write new folder number back to eeprom
  advanceDumpFolderNumber();
}

void printAndIncrementFolder(bool displayClear = false) {
  printAndIncrementFolder(displayClear, false);
}

// Only call after createFolder(..., "ROM", ...) in the same operation.
static void showRomOutputFolder(bool clear) {
#if OPTION_SD_ROM_COMMON_SETUP
  printAndIncrementFolder(clear, PcLink::connected() && !PcLink::usingPcStorage());
#else
  printAndIncrementFolder(clear);
#endif
}
static bool openNamedRomOutputFile() {
#if OPTION_SD_ROM_COMMON_SETUP
  if (!PcLink::usingPcStorage()) return myFile.openPhysicalDumpFile(folder, fileName);
#endif
  return openNamedOutputFile();
}

void createFolderAndOpenFile(const char* system, const char* subfolder, const char* gameName, const char* fileSuffix) {
  createFolder(system, subfolder, gameName, fileSuffix);
#if OPTION_SD_ROM_COMMON_SETUP
  if (subfolder && !strcmp(subfolder, "ROM") && !PcLink::usingPcStorage()) {
    showRomOutputFolder(true);
    if (!openNamedRomOutputFile()) fatalSdError();
    return;
  }
#endif
  printAndIncrementFolder(true);

  if (!openNamedOutputFile()) {
    fatalSdError();
  }
}

#if OPTION_SD_ROM_WRITE_FAST
// Share the exact-length SD writer setup/teardown; no extra static buffer.
static void __attribute__((noinline)) beginSdRomWrite(SdRomWriteScope& scope, uint32_t bytes) {
  if (!bytes || PcLink::usingPcStorage()) return;
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3
  const bool allowDedicated = true;
#else
  const bool allowDedicated = false;
#endif
  const uint32_t started = OPTION_VERBOSE_PROFILE ? micros() : 0;
  const GbaSdPreallocStatus status = scope.begin(myFile, sd, bytes, allowDedicated);
  if (status == GBA_SD_PREALLOC_FAILED)
    print_FatalError(UI_TEXT("SD ROM reserve/restore failed"));
  if (OPTION_VERBOSE_PROFILE && PcLink::connected()) {
    pcPrintSdMetric(F("[SD ROM write] preallocate="), uint8_t(status));
    pcPrintFlash(SD_SHARED_FLASH(dedicated)); PcConsole.print(sd.physicalDedicatedSpi());
    pcPrintFlash(SD_SHARED_FLASH(prepUs)); PcConsole.println(micros() - started);
  }
}
static void __attribute__((noinline)) finishSdRomWrite(SdRomWriteScope& scope) {
  if (!scope.finish(myFile, sd))
    print_FatalError(SD_SHARED_FLASH(romCloseFailed));
}
#if (defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST)
// Always distinguish an eligible hardware pipeline from a plain FASTCRC
// writer, even in compact builds. Fused/missed block counts remain verbose.
static void __attribute__((noinline)) reportPceWsSdMode(const SdRomWriteScope& scope, bool prefetch) {
  if (PcLink::usingPcStorage() || !PcLink::connected()) return;
  pcPrintSdMetric(F("[SD PCE/WS] reserved="), scope.expected != 0);
  pcPrintFlash(UI_TEXT(" dedicated=")); PcConsole.print(sd.physicalDedicatedSpi());
  pcPrintSdMetric(F(" prefetch="), prefetch);
  const bool avrSelected = prefetch && OPTION_PCE_WS_SD_AVR && OPTION_SD_FASTCRC_TIGHT;
  pcPrintFlash(UI_TEXT(" avr_selected="));
#if OPTION_PCE_WS_SD_PHASE46
  PcConsole.print(avrSelected);
  pcPrintFlash(UI_TEXT(" scheduled="));
#endif
  PcConsole.println(avrSelected);
}
#endif
#endif

#if SD_OTHER_FASTCRC_ENABLED
static void beginSdFastStream(SdRomFastStream& stream, uint32_t bytes) {
  if (!PcLink::usingPcStorage() && stream.begin(myFile, bytes))
    sdHostCrcTable(false);
}
// Keep the exact legacy write call when FAST is not eligible. No global
// observer and no effect on file writes outside these explicit ROM paths.
static void __attribute__((noinline)) writeSdFastStream(SdRomFastStream& stream,
    SdRomWriteScope& scope, const uint8_t* data, uint16_t count, bool sumBytes) {
#if !defined(ENABLE_GBX) && !(defined(ENABLE_WS) && OPTION_WS_ROM_FAST)
  (void)sumBytes;
#endif
  if (!stream.write(myFile, data, count, [sumBytes](const uint8_t* p, uint32_t raw, uint16_t& sum) {
#if defined(ENABLE_GBX) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST)
        if (sumBytes) return sdFastCrcSumUpdate512(p, raw, sum);
#else
        (void)sumBytes;
        (void)sum;
#endif
        return sdFastCrcUpdate512(p, raw, PcLink::crc32FlashTable());
      })) {
    if (scope.expected) scope.finish(myFile, sd);
    else myFile.closePhysicalDumpChecked();
    print_FatalError(UI_TEXT("SD FASTCRC write failed"));
  }
}
static void __attribute__((noinline)) finishSdFastStream(SdRomFastStream& stream,
                                                       SdRomWriteScope& scope) {
  if (!stream.total) {
    if (!scope.finish(myFile, sd)) print_FatalError(SD_SHARED_FLASH(romCloseFailed));
    return;
  }
  const bool complete = stream.complete(stream.total);
  const bool closed = scope.expected ? scope.finish(myFile, sd) :
                                      stream.closeComplete(myFile, stream.total);
  if (!complete || !closed) print_FatalError(UI_TEXT("SD FASTCRC incomplete/close failed"));
  pcPrintSdMetricLine(F("[SD FASTCRC] mode=FAST readback=0 bytes="), stream.bytes);
  println_Msg(SD_SHARED_FLASH(fastNoReread));
}
#endif

#if SD_OTHER_PREFETCH_ENABLED || SD_N64_PREFETCH_ENABLED
// The SD driver invokes this synchronously only for the armed direct
// sector send. The cartridge read function retains the original GPIO
// sequencing, delays and adapter handling; no mapper writes occur here.
struct SdRomPairSpi {
  void start(uint8_t value) { SPDR = value; }
  void wait() { while (!(SPSR & _BV(SPIF))) {} }
  void end() { (void)SPDR; }
};
struct SdRomPairContext {
  SdRomReadPair readPair;
  SdFastCrcCandidate* candidate;
  SdRomPairSum mode;
  SdRomSectorKernel kernel;
};
static SdRomPairContext* sdRomPairContext;
static void sendSdRomPair512(const uint8_t* src, uint8_t* dst, uint32_t address) {
  if (sdRomPairContext->kernel) {
    sdRomPairContext->kernel(src, dst, address, *sdRomPairContext->candidate);
    return;
  }
  SdRomPairSpi bus;
  const uint32_t* table = PcLink::crc32FlashTable();
  sdRomSendPair512(src, dst, address, *sdRomPairContext->candidate,
      sdRomPairContext->mode, bus, sdRomPairContext->readPair,
      [table](uint32_t raw, uint8_t value) {
        return crc32TableByte<false>(raw, value, table);
      });
}
static void __attribute__((noinline)) beginSdOtherPrefetch(SdRomPairPipeline& pipeline,
    const SdRomFastStream& stream, const SdRomWriteScope& scope, bool ramCrc, bool borrowPc) {
  if (stream.total && scope.expected == stream.total && sd.physicalDedicatedSpi()) {
    pipeline.extra = PcLink::acquireSdFastPrefetch(ramCrc, borrowPc);
    if (pipeline.extra) sdHostCrcTable(PcLink::sdFastPrefetchRamTable() != nullptr);
  }
}
static void __attribute__((noinline)) releaseSdOtherPrefetchBuffer(SdRomPairPipeline& pipeline) {
  PcLink::releaseSdFastPrefetch(pipeline.extra);
  pipeline.extra = nullptr;
}
static void __attribute__((noinline)) writeSdOtherPrefetch(SdRomPairPipeline& pipeline,
    SdRomFastStream& stream, SdRomWriteScope& scope, uint32_t nextAddress, bool more,
    SdRomReadPair readPair, SdRomPairSum sumMode, SdRomSectorKernel kernel) {
  SdRomPairContext context{readPair, nullptr, sumMode, kernel};
  const bool ok = pipeline.write(myFile, stream, sdBuffer, nextAddress, more, sumMode,
    [&context](const uint8_t* src, uint8_t* dst, uint32_t address, SdFastCrcCandidate& candidate) {
      context.candidate = &candidate;
      sdRomPairContext = &context;
      sd.preparePhysicalWritePrefetch(src, dst, address, sendSdRomPair512,
                                      OPTION_SD_FASTCRC_TIGHT && context.kernel != nullptr);
    },
    [](size_t written) {
      const bool hit = sd.finishPhysicalWritePrefetch(written);
      sdRomPairContext = nullptr;
      return hit;
    },
    [](const uint8_t* data, uint32_t raw, uint16_t& sum, SdRomPairSum mode) {
      sum = 0;
#if (defined(ENABLE_GBX) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST)) && OPTION_SD_OTHER_FASTCRC
      if (mode == SD_PAIR_BYTES) return sdFastCrcSumUpdate512(data, raw, sum);
#endif
#if defined(ENABLE_MD)
      if (mode == SD_PAIR_BE16)
        for (uint16_t i = 0; i < 512; i += 2)
          sum += (uint16_t(data[i]) << 8) | data[i + 1];
#endif
      return sdFastCrcUpdate512(data, raw, PcLink::crc32FlashTable());
    });
  if (!ok) {
    releaseSdOtherPrefetchBuffer(pipeline);
    scope.finish(myFile, sd);
    print_FatalError(UI_TEXT("SD FASTCRC pipeline write failed"));
  }
}
static void __attribute__((noinline)) finishSdOtherPrefetch(SdRomPairPipeline& pipeline,
                                                           const SdRomFastStream& stream) {
#if OPTION_VERBOSE_PROFILE
  const bool enabled = pipeline.extra != nullptr;
#endif
  releaseSdOtherPrefetchBuffer(pipeline);
#if OPTION_VERBOSE_PROFILE
  if (stream.total && PcLink::connected()) {
    pcPrintSdMetric(F("[SD ROM pipeline] enabled="), enabled);
    pcPrintSdMetric(SD_SHARED_FLASH(fusedBlocks), pipeline.fused);
    pcPrintSdMetricLine(SD_SHARED_FLASH(misses), pipeline.misses);
  }
#else
  (void)stream;
#endif
}
#endif

static bool pcDirectDatabaseSelection = false;
static uint32_t pcDirectDatabaseOffset = 0;

// move file pointer to first game line with matching letter. If no match is found the last database entry is selected
void seek_first_letter_in_database(FsFile& database, byte myLetter) {
  char gamename_str[3];
#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  println_Log(F("Select Mapping from List"));
  dont_log = true;
#endif
  const uint32_t dataStart = indexedTextStartP55(database);
  database.seekSet(dataStart);
  if (pcDirectDatabaseSelection) {
    // The PC game list uses offsets in the unindexed record body.
    if (pcDirectDatabaseOffset >= database.fileSize() - dataStart ||
        !database.seekSet(dataStart + pcDirectDatabaseOffset))
      print_FatalError(UI_TEXT("DB selection invalid"));
#ifdef ENABLE_GLOBAL_LOG
    dont_log = false;
#endif
    return;
  }
  // Skip ahead to selected starting letter
  if ((myLetter > 0) && (myLetter <= 26)) {
    myLetter += 'A' - 1;
    do {
      // Read current name
      get_line(gamename_str, &database, 2);
      // Skip data line
      skip_line(&database);
      // Skip empty line
      skip_line(&database);

    } while (database.available() && gamename_str[0] != myLetter);
    rewind_line(database, 3, dataStart);
  }
#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
}

#if ( \
  defined(ENABLE_ARC) || defined(ENABLE_FAIRCHILD) || defined(ENABLE_VECTREX) || defined(ENABLE_BALLY) || defined(ENABLE_PV1000) || defined(ENABLE_PYUUTA) || defined(ENABLE_RCA) || defined(ENABLE_TRS80) || defined(ENABLE_LEAP) || defined(ENABLE_LJ) || defined(ENABLE_VSMILE))
// read single digit data line as byte
void readDataLineSingleDigit(FsFile& database, void* byteData) {
  // Read rom size
  (*(byte*)byteData) = database.read() - 48;

  // Skip rest of line
  database.seekCur(2);
}
#endif

#if ( \
  defined(ENABLE_ODY2) || defined(ENABLE_7800) || defined(ENABLE_C64) || defined(ENABLE_JAGUAR) || defined(ENABLE_VIC20) || defined(ENABLE_ATARI8))
struct database_entry_mapper_size {
  byte gameMapper;
  byte gameSize;
};

// read database entry with mapper and size digits
void readDataLineMapperSize(FsFile& database, void* entry) {
  struct database_entry_mapper_size* castEntry = (database_entry_mapper_size*)entry;
  // Read mapper
  castEntry->gameMapper = database.read() - 48;

  // if next char is not a semicolon expect an additional digit
  char temp = database.read();
  if (temp != ',') {
    castEntry->gameMapper = (castEntry->gameMapper * 10) + (temp - 48);
    // Skip over semicolon
    database.seekCur(1);
  }

  // Read rom size
  castEntry->gameSize = database.read() - 48;

  // Skip rest of line
  database.seekCur(2);
}
#endif

// navigate through the database file using OSSC input buttons. Requires function pointer readData for reading device specific data line from database
// printDataLine - optional callback for printing device specific data informations about the currently browsed game
// setRomName - callback function to set rom name if game is selected
// returns true if a game was selected, false otherwise
boolean checkCartSelection(FsFile& database, void (*readData)(FsFile&, void*), void* data, void (*printDataLine)(void*) = NULL, void (*setRomName)(const char* input) = NULL) {
  char gamename[128];
  uint8_t fastScrolling = 1;
  const uint32_t dataStart = indexedTextStartP55(database);

  // Display database
  while (database.available()) {
#ifdef ENABLE_GLOBAL_LOG
    // Disable log to prevent unnecessary logging
    dont_log = true;
#endif
    display_Clear();

    get_line(gamename, &database, sizeof(gamename));

    readData(database, data);

    skip_line(&database);

    if (pcDirectDatabaseSelection) {
      pcDirectDatabaseSelection = false;
      // Normal on-reader selection applies the parsed record through this
      // callback before accepting it. Direct PC selection must do the same;
      // NES uses it to populate mapper/PRG/CHR/RAM from the iNES header.
      if (printDataLine) printDataLine(data);
      if (setRomName) setRomName(gamename);
      database.close();
      return true;
    }

    println_Msg(UI_TEXT("Select your cartridge"));
    printBlankLine();
    println_Msg(gamename);

    if (printDataLine) {
      printDataLine(data);
    }
    printBlankLine();

#if defined(ENABLE_OLED)
    print_STR(press_to_change_STR, 0);
    if (fastScrolling > 1)
      println_Msg(UI_SHARED(textFast));
    else
      printEmptyRamLine();
    print_STR(right_to_select_STR, 1);
#elif defined(ENABLE_LCD)
    print_STR(rotate_to_change_STR, 0);
    if (fastScrolling > 1)
      println_Msg(UI_SHARED(textFast));
    else
      printEmptyRamLine();
    print_STR(press_to_select_STR, 1);
#elif defined(SERIAL_MONITOR)
    println_Msg(UI_SHARED(textUDToChange));
    println_Msg(UI_SHARED(textSpaceZeroToSelect));
#endif
    display_Update();

#ifdef ENABLE_GLOBAL_LOG
    // Enable log again
    dont_log = false;
#endif
#ifdef PC_MENU
    // This database browser is not a numbered question_box, so advertise its
    // four physical-control equivalents explicitly to the PC tool.
    reportControlMode(F("cartridge-select"));
    PcLink::menuReady();
#endif
    uint8_t b = 0;
    while (1) {
#ifdef PC_MENU
#ifdef ENABLE_NES
      // Safe NES-only escape from the database candidate browser.
      // Transfer and flash routines never read commands in this loop.
      if (mode == CORE_NES && pcMenuInputReady() && PcConsole.peek() == '!') {
        readPcMenuByte();
        resetArduino();
      }
#endif  // ENABLE_NES
#endif  // PC_MENU
      // Check button input
      b = standaloneCandidate(3) ? 3 : checkButton();

      // Next
      if (b == 1) {
        // 1: Next record
        if (fastScrolling > 1) {
          for (uint8_t skipped = 0; skipped < fastScrolling * 3; skipped++) {
            skip_line(&database);
          }
        }
        break;
      }

      // Previous
      else if (b == 2) {
        // 2: Previous record
        rewind_line(database, fastScrolling * 3 + 3, dataStart);
        break;
      }

      // Selection
      else if (b == 3) {
        if (setRomName) {
          setRomName(gamename);
        }
        database.close();
        return true;
      }

      else if (b == 4) {
        // 4: Toggle Fast Scrolling
        if (fastScrolling == 1)
          fastScrolling = 30;
        else
          fastScrolling = 1;
#ifdef PC_MENU
        // The record does not redraw for this action, so explicitly unlock
        // the PC controls again after its input acknowledgement.
        PcLink::menuReady();
#endif
        continue;
      }
    }
  }
  return false;
}

static bool pcCustomControlActive = false;
static char pcDirectMenuCode = 0;

void pcPhysicalControlsReady() {
#ifdef PC_MENU
  if (!pcCustomControlActive)
    reportControlMode(F("physical-buttons"));
  PcLink::menuReady();
#endif
}

void pcAlphabetReady(byte index, const char* databaseName) {
  standaloneError();
#ifdef PC_MENU
#ifdef ENABLE_NES
  // Capability marker: older firmware must not receive the '!' escape.
  if (mode == CORE_NES)
    reportControlMode(F("nes-reset-supported"));
#endif  // ENABLE_NES
  pcPrintFlash(F("[Control] alphabet\t"));
  PcConsole.print(index);
  pcMenuChar('\t');
  pcMenuRamLine(databaseName);
  PcLink::menuReady();
#endif
}

void printInstructions() {
  printBlankLine();

#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  bool wasnt_logging = dont_log; // Remember if we were logging or not
  dont_log = true;
#endif
#if defined(ENABLE_OLED)
  print_STR(press_to_change_STR, 1);
  print_STR(right_to_select_STR, 1);
#elif defined(ENABLE_LCD)
  print_STR(rotate_to_change_STR, 1);
  print_STR(press_to_select_STR, 1);
#elif defined(SERIAL_MONITOR)
  println_Msg(UI_SHARED(textUDToChange));
  println_Msg(UI_SHARED(textSpaceZeroToSelect));
#endif /* ENABLE_OLED | ENABLE_LCD | SERIAL_MONITOR */
  display_Update();
  pcPhysicalControlsReady();
#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = wasnt_logging; // Return to original state
#endif
}

// Every current caller supplies a NUL-terminated field of at most 8 bytes.
// Preserve base-16 strtoul value semantics, including ASCII whitespace,
// sign, optional 0x prefix, embedded NUL and the first non-hex character.
// Overflow cannot occur in an eight-byte field. No caller uses endptr.
static uint32_t __attribute__((noinline,noclone)) parseBoundedHexP53(const char* p) {
  while (*p == ' ' || (uint8_t(*p) >= 9 && uint8_t(*p) <= 13)) ++p;
  const bool negative = *p == '-';
  if (negative || *p == '+') ++p;
  if (*p == '0' && (uint8_t(p[1]) | 0x20) == 'x') p += 2;
  uint32_t value = 0;
  for (;;) {
    uint8_t c = uint8_t(*p++);
    uint8_t d = c - '0';
    if (d > 9) {
      d = (c | 0x20) - 'a';
      if (d > 5) break;
      d += 10;
    }
    value = (value << 4) | d;
  }
  return negative ? 0U - value : value;
}

#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
#ifdef PC_MENU
static void __attribute__((noinline)) readDirectMenuDigitsR128(char* encoded, uint8_t digits) {
  for (uint8_t i = 0; i < digits; ++i) {
    unsigned long deadline = millis() + 3000UL;
    while (!pcMenuInputReady() && (long)(millis() - deadline) < 0) shortDelayMs(1);
    int value = readPcMenuByte();
    encoded[i] = value < 0 ? '0' : (char)value;
  }
  encoded[digits] = 0;
}

static unsigned long readDirectMenuHex(uint8_t digits) {
  char encoded[9]; // The two commands carry 2 and 8 hex characters.
  readDirectMenuDigitsR128(encoded, digits);
  return parseBoundedHexP53(encoded);
}
#endif

int navigateMenu(int min, int max, void (*printSelection)(int)) {
  standaloneError();
  uint8_t b = 0;
  int i = min;

  // Check Button Status
#if defined(ENABLE_OLED)
  boolean& buttonVal1 = oledButton1.buttonVal;
  buttonVal1 = (PIND & (1 << 7));  // PD7
#elif defined(ENABLE_LCD)
  boolean buttonVal1 = (PING & (1 << 2));  //PG2
#endif /* ENABLE_OLED | ENABLE_LCD */

  if (buttonVal1 == LOW) {  // Button Pressed
    while (1) {             // Scroll Mapper List
#if defined(ENABLE_OLED)
      buttonVal1 = (PIND & (1 << 7));  // PD7
#elif defined(ENABLE_LCD)
      buttonVal1 = (PING & (1 << 2));      // PG2
#endif /* ENABLE_OLED | ENABLE_LCD */

      if (buttonVal1 == HIGH) {  // Button Released
        // Correct Overshoot
        if (i == min)
          i = max;
        else
          i--;
        break;
      }
      printSelection(i);
      display_Update();
      if (i == max)
        i = min;
      else
        i++;
      shortDelayMs(250);
    }
  }
  b = 0;

  printSelection(i);
  printInstructions();

  while (1) {
#ifdef PC_MENU
    if (pcDirectMenuCode && pcMenuInputReady() && PcConsole.peek() == pcDirectMenuCode) {
      readPcMenuByte();
      int selected = (int)readDirectMenuHex(2);
      if (selected >= min && selected <= max) return selected;
      PcLink::menuReady();
    }
#endif
    b = checkButton();
    if (b == 2) {  // Previous Mapper (doubleclick)
      if (i == min)
        i = max;
      else
        i--;

      // Only update display after input because of slow LCD library
      printSelection(i);
      printInstructions();
    }
    if (b == 1) {  // Next Mapper (press)
      if (i == max)
        i = min;
      else
        i++;

      // Only update display after input because of slow LCD library
      printSelection(i);
      printInstructions();
    }
    if (b == 3) {  // Long Press - Execute (hold)
      return i;
    }
  }
}
#elif defined(SERIAL_MONITOR)
int navigateMenu(__attribute__((unused)) int min, __attribute__((unused)) int max, void (*printSelection)(int)) {
  printSelection(0);
  pcPrintlnFlash(UI_TEXT("Enter number to change:_"));
  while (!pcMenuInputReady()) {}
  int selectedNumber = PcConsole.parseInt();
  fixedDelayMs<200>();
  return selectedNumber;
}
#endif /* (ENABLE_OLED | ENABLE_LCD) */

#if (defined(ENABLE_OLED) || defined(ENABLE_LCD))
static void __attribute__((noinline)) drawAlphabetHighlightR102(byte selection, byte line, const char* databaseName) {
  display.setDrawColor(1);
  display.drawLine(4 + selection * 16, 10 + line * 16, 9 + selection * 16, 10 + line * 16);
  display_Update();
  pcAlphabetReady(selection + line * 7, databaseName);
}

void starting_letter__subDraw(byte selection, byte line, const char* databaseName) {
  display.setDrawColor(0);
  for (uint8_t i = 0; i < 4; i++) display.drawLine(0, 10 + i * 16, 128, 10 + i * 16);
  drawAlphabetHighlightR102(selection, line, databaseName);
}
#endif /* (ENABLE_OLED | ENABLE_LCD) */

byte starting_letter(const char* databaseName) {
#ifdef ENABLE_GLOBAL_LOG
  // Disable log to prevent unnecessary logging
  dont_log = true;
#endif

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  byte selection = 0;
  byte line = 0;

  display_Clear();

  println_Msg(UI_TEXT("[#] [A] [B] [C] [D] [E] [F]"));
  printBlankLine();
  println_Msg(UI_TEXT("[G] [H] [ I ] [J] [K] [L] [M]"));
  printBlankLine();
  println_Msg(UI_TEXT("[N] [O] [P] [Q] [R] [S] [T]"));
  printBlankLine();
  println_Msg(UI_TEXT("[U] [V] [W] [X] [Y] [Z] [?]"));

  // Draw selection line
  drawAlphabetHighlightR102(selection, line, databaseName);

  while (1) {
#ifdef PC_MENU
    // PC game-list selection sends an ASCII-hex database byte offset. This
    // avoids the reader scanning from A to Z over the serial filesystem.
    if (pcMenuInputReady()) {
      char direct = PcConsole.peek();
#ifdef ENABLE_NES
      // One-command NES return to the system menu on manual alphabet screen.
      if (mode == CORE_NES && direct == '!') {
        readPcMenuByte();
        resetArduino();
      }
#endif  // ENABLE_NES
      if (direct == '@') {
        readPcMenuByte();
        pcDirectDatabaseOffset = readDirectMenuHex(8);
        pcDirectDatabaseSelection = true;
        clearAndRefreshFlashLine(FS(SharedFlashText::textPleaseWait));
        break;
      } else if (direct == '?') {
        readPcMenuByte();
        selection = 6;
        line = 3;
        break;
      }
    }
#endif
    uint8_t b = checkButton();
    if (b == 2) {  // Previous
      if (selection == 0) {
        selection = 6;
        line = line == 0 ? 3 : line - 1;
      } else {
        selection--;
      }
      starting_letter__subDraw(selection, line, databaseName);
    } else if (b == 1) {  // Next
      if (selection == 6) {
        selection = 0;
        line = line == 3 ? 0 : line + 1;
      } else {
        selection++;
      }
      starting_letter__subDraw(selection, line, databaseName);
    } else if (b == 3) {  // Long Press - Execute
      if ((selection + line * 7) != 27) {
        clearAndRefreshFlashLine(FS(SharedFlashText::textPleaseWait));
      }
      break;
    }
  }
  return (selection + line * 7);
#elif defined(SERIAL_MONITOR)
  pcPrintlnFlash(UI_TEXT("Enter first letter: "));
  while (!pcMenuInputReady()) {
  }

  // Read the incoming byte:
  byte incomingByte = readPcMenuByte();
  return incomingByte;
#endif

#ifdef ENABLE_GLOBAL_LOG
  // Enable log again
  dont_log = false;
#endif
}

void print_MissingModule(void) {
  clearAndPrintFlashLine(UI_TEXT("Please enable module"));
  print_FatalError(UI_TEXT("in Config.h."));
}

/******************************************
  Main menu
*****************************************/
constexpr char modeItem1[] PROGMEM = "Game Boy";
constexpr char modeItem2[] PROGMEM = "NES/Famicom";
constexpr char modeItem3[] PROGMEM = "Super Nintendo/SFC";
constexpr char modeItem4[] PROGMEM = "Nintendo 64 (3V)";
constexpr char modeItem5[] PROGMEM = "Mega Drive/Genesis";
constexpr char modeItem6[] PROGMEM = "SMS/GG/MIII/SG-1000";
constexpr char modeItem7[] PROGMEM = "PC Engine/TG16";
constexpr char modeItem8[] PROGMEM = "WonderSwan (3V)";
constexpr char modeItem9[] PROGMEM = "NeoGeo Pocket (3V)";
constexpr char modeItem10[] PROGMEM = "Intellivision";
constexpr char modeItem11[] PROGMEM = "Colecovision";
constexpr char modeItem12[] PROGMEM = "Virtual Boy";
constexpr char modeItem13[] PROGMEM = "Watara Supervision (3V)";
constexpr char modeItem14[] PROGMEM = "Pocket Challenge W";
constexpr char modeItem15[] PROGMEM = "Atari 2600";
constexpr char modeItem16[] PROGMEM = "Magnavox Odyssey 2";
constexpr char modeItem17[] PROGMEM = "Arcadia 2001";
constexpr char modeItem18[] PROGMEM = "Fairchild Channel F";
constexpr char modeItem19[] PROGMEM = "Super A'can";
constexpr char modeItem20[] PROGMEM = "MSX";
constexpr char modeItem21[] PROGMEM = "Pokemon Mini (3V)";
constexpr char modeItem22[] PROGMEM = "Casio Loopy";
constexpr char modeItem23[] PROGMEM = "Commodore 64";
constexpr char modeItem24[] PROGMEM = "Atari 5200";
constexpr char modeItem25[] PROGMEM = "Atari 7800";
constexpr char modeItem26[] PROGMEM = "Atari Jaguar";
constexpr char modeItem27[] PROGMEM = "Atari Lynx";
constexpr char modeItem28[] PROGMEM = "Vectrex";
constexpr char modeItem29[] PROGMEM = "Atari 8-bit";
constexpr char modeItem30[] PROGMEM = "Bally Astrocade";
constexpr char modeItem31[] PROGMEM = "Bandai LJ";
constexpr char modeItem32[] PROGMEM = "Bandai LJ Pro";
constexpr char modeItem33[] PROGMEM = "Casio PV-1000";
constexpr char modeItem34[] PROGMEM = "Commodore VIC-20";
constexpr char modeItem35[] PROGMEM = "LF Leapster (3V)";
constexpr char modeItem36[] PROGMEM = "RCA Studio II";
constexpr char modeItem37[] PROGMEM = "TI-99";
constexpr char modeItem38[] PROGMEM = "Tomy Pyuuta";
constexpr char modeItem39[] PROGMEM = "TRS-80";
constexpr char modeItem40[] PROGMEM = "Vtech V.Smile (3V)";
constexpr char modeItem41[] PROGMEM = "Flashrom Programmer";
constexpr char modeItem42[] PROGMEM = "CP System III";
constexpr char modeItem43[] PROGMEM = "Self Test (3V)";
constexpr char modeItem44[] PROGMEM = "About";

static const char* const modeOptions[] PROGMEM = {
#ifdef ENABLE_GBX
  modeItem1,
#endif
#ifdef ENABLE_NES
  modeItem2,
#endif
#ifdef ENABLE_SNES
  modeItem3,
#endif
#ifdef ENABLE_N64
  modeItem4,
#endif
#ifdef ENABLE_MD
  modeItem5,
#endif
#ifdef ENABLE_SMS
  modeItem6,
#endif
#ifdef ENABLE_PCE
  modeItem7,
#endif
#ifdef ENABLE_WS
  modeItem8,
#endif
#ifdef ENABLE_NGP
  modeItem9,
#endif
#ifdef ENABLE_INTV
  modeItem10,
#endif
#ifdef ENABLE_COLV
  modeItem11,
#endif
#ifdef ENABLE_VBOY
  modeItem12,
#endif
#ifdef ENABLE_WSV
  modeItem13,
#endif
#ifdef ENABLE_PCW
  modeItem14,
#endif
#ifdef ENABLE_2600
  modeItem15,
#endif
#ifdef ENABLE_ODY2
  modeItem16,
#endif
#ifdef ENABLE_ARC
  modeItem17,
#endif
#ifdef ENABLE_FAIRCHILD
  modeItem18,
#endif
#ifdef ENABLE_SUPRACAN
  modeItem19,
#endif
#ifdef ENABLE_MSX
  modeItem20,
#endif
#ifdef ENABLE_POKE
  modeItem21,
#endif
#ifdef ENABLE_LOOPY
  modeItem22,
#endif
#ifdef ENABLE_C64
  modeItem23,
#endif
#ifdef ENABLE_5200
  modeItem24,
#endif
#ifdef ENABLE_7800
  modeItem25,
#endif
#ifdef ENABLE_JAGUAR
  modeItem26,
#endif
#ifdef ENABLE_LYNX
  modeItem27,
#endif
#ifdef ENABLE_VECTREX
  modeItem28,
#endif
#ifdef ENABLE_ATARI8
  modeItem29,
#endif
#ifdef ENABLE_BALLY
  modeItem30,
#endif
#ifdef ENABLE_LJ
  modeItem31,
#endif
#ifdef ENABLE_LJPRO
  modeItem32,
#endif
#ifdef ENABLE_PV1000
  modeItem33,
#endif
#ifdef ENABLE_VIC20
  modeItem34,
#endif
#ifdef ENABLE_LEAP
  modeItem35,
#endif
#ifdef ENABLE_RCA
  modeItem36,
#endif
#ifdef ENABLE_TI99
  modeItem37,
#endif
#ifdef ENABLE_PYUUTA
  modeItem38,
#endif
#ifdef ENABLE_TRS80
  modeItem39,
#endif
#ifdef ENABLE_VSMILE
  modeItem40,
#endif
#ifdef ENABLE_FLASH8
  modeItem41,
#endif
#ifdef ENABLE_CPS3
  modeItem42,
#endif
#ifdef ENABLE_SELFTEST
  modeItem43,
#endif
  modeItem44, FSTRING_RESET

};

uint8_t pageMenu(const __FlashStringHelper* question, const char* const* menuStrings, uint8_t entryCount, uint8_t default_choice = 0) {
  // Create menu
  uint8_t modeMenu;
  uint8_t num_answers;
  uint8_t option_offset;

  // Menu spans across multiple pages
  currPage = 1;
  lastPage = 1;

  numPages = (entryCount / 7) + ((entryCount % 7) != 0);

  do {
    option_offset = (currPage - 1) * 7;
    num_answers = ((entryCount < (option_offset + 7)) ? entryCount - option_offset : 7);

    // Copy menuOptions out of progmem
    convertPgm(menuStrings + option_offset, num_answers);
    modeMenu = question_box(question, menuOptions, num_answers, default_choice) + option_offset;
  } while (numPages != 0);

  // Reset page number
  currPage = 1;

  return modeMenu;
}

// All included slots
typedef void (*SystemMenuActionR51)();
struct SystemMenuEntryR51 {
  SystemMenuActionR51 setup;
  SystemMenuActionR51 menu;
};

#ifdef ENABLE_NES
static void enterNesSystemMenuR51() {
  mode = CORE_NES;
  clearAndUpdateDisplay();
  setup_NES();
  for (size_t c = 0; c < 512; c++) {
    read_prg_byte(0x8000 + c);
    read_prg_byte(0xE000 + c);
  }
  getMapping();
  checkStatus_NES();
  nesMenu();
}
#endif


#ifdef ENABLE_SNES
static void enterSnesSystemMenuR51() {
  pcPrintlnFlash(UI_TEXT("[Menu] entering SNES"));
  snsMenu();
}
#endif


#ifdef ENABLE_WS
static void enterWsSystemMenuR51() {
  clearAndUpdateDisplay();
  if (!setup_WS()) return;
  mode = CORE_WS;
  wsMenu();
}
#endif


#ifdef ENABLE_NGP
static void enterNgpSystemMenuR51() {
  clearAndUpdateDisplay();
  setup_NGP();
  mode = CORE_NGP;
}
#endif


static const SystemMenuEntryR51 systemMenuActionsR51[] PROGMEM = {
#ifdef ENABLE_GBX
  { nullptr, gbxMenu },
#endif
#ifdef ENABLE_NES
  { nullptr, enterNesSystemMenuR51 },
#endif
#ifdef ENABLE_SNES
  { nullptr, enterSnesSystemMenuR51 },
#endif
#ifdef ENABLE_N64
  { nullptr, n64Menu },
#endif
#ifdef ENABLE_MD
  { nullptr, mdMenu },
#endif
#ifdef ENABLE_SMS
  { nullptr, smsMenu },
#endif
#ifdef ENABLE_PCE
  { nullptr, pcsMenu },
#endif
#ifdef ENABLE_WS
  { nullptr, enterWsSystemMenuR51 },
#endif
#ifdef ENABLE_NGP
  { nullptr, enterNgpSystemMenuR51 },
#endif
#ifdef ENABLE_INTV
  { setup_INTV, intvMenu },
#endif
#ifdef ENABLE_COLV
  { setup_COL, colMenu },
#endif
#ifdef ENABLE_VBOY
  { setup_VBOY, vboyMenu },
#endif
#ifdef ENABLE_WSV
  { setup_WSV, wsvMenu },
#endif
#ifdef ENABLE_PCW
  { setup_PCW, pcwMenu },
#endif
#ifdef ENABLE_2600
  { setup_2600, a2600Menu },
#endif
#ifdef ENABLE_ODY2
  { setup_ODY2, ody2Menu },
#endif
#ifdef ENABLE_ARC
  { setup_ARC, arcMenu },
#endif
#ifdef ENABLE_FAIRCHILD
  { setup_FAIRCHILD, fairchildMenu },
#endif
#ifdef ENABLE_SUPRACAN
  { nullptr, setup_SuprAcan },
#endif
#ifdef ENABLE_MSX
  { setup_MSX, msxMenu },
#endif
#ifdef ENABLE_POKE
  { setup_POKE, pokeMenu },
#endif
#ifdef ENABLE_LOOPY
  { setup_LOOPY, loopyMenu },
#endif
#ifdef ENABLE_C64
  { setup_C64, c64Menu },
#endif
#ifdef ENABLE_5200
  { setup_5200, a5200Menu },
#endif
#ifdef ENABLE_7800
  { setup_7800, a7800Menu },
#endif
#ifdef ENABLE_JAGUAR
  { setup_Jag, jagMenu },
#endif
#ifdef ENABLE_LYNX
  { setup_LYNX, lynxMenu },
#endif
#ifdef ENABLE_VECTREX
  { setup_VECTREX, vectrexMenu },
#endif
#ifdef ENABLE_ATARI8
  { setup_ATARI8, atari8Menu },
#endif
#ifdef ENABLE_BALLY
  { setup_BALLY, ballyMenu },
#endif
#ifdef ENABLE_LJ
  { setup_LJ, ljMenu },
#endif
#ifdef ENABLE_LJPRO
  { setup_LJPRO, ljproMenu },
#endif
#ifdef ENABLE_PV1000
  { setup_PV1000, pv1000Menu },
#endif
#ifdef ENABLE_VIC20
  { setup_VIC20, vic20Menu },
#endif
#ifdef ENABLE_LEAP
  { setup_LEAP, leapMenu },
#endif
#ifdef ENABLE_RCA
  { setup_RCA, rcaMenu },
#endif
#ifdef ENABLE_TI99
  { setup_TI99, ti99Menu },
#endif
#ifdef ENABLE_PYUUTA
  { setup_PYUUTA, pyuutaMenu },
#endif
#ifdef ENABLE_TRS80
  { setup_TRS80, trs80Menu },
#endif
#ifdef ENABLE_VSMILE
  { setup_VSMILE, vsmileMenu },
#endif
#ifdef ENABLE_FLASH8
#ifdef ENABLE_VSELECT
  { setup_FlashVoltage, flashMenu },
#else
  { nullptr, flashMenu },
#endif
#endif
#if (defined(ENABLE_CPS3) && defined(ENABLE_FLASH8) && defined(ENABLE_FLASH16))
  { nullptr, cpsMenu },
#endif
#ifdef ENABLE_SELFTEST
  { nullptr, selfTest },
#endif
  { nullptr, aboutScreen },
  { nullptr, resetArduino }
};
static_assert((sizeof(systemMenuActionsR51) / sizeof(systemMenuActionsR51[0])) == SYSTEM_MENU_TOTAL,
              "systemMenuActionsR51 must follow SYSTEM_MENU");

void mainMenu() {
  const uint8_t selected = pageMenu(FS(SharedFlashText::textOpenSourceCartReader), modeOptions, SYSTEM_MENU_TOTAL);
  if (selected >= SYSTEM_MENU_TOTAL) {
    print_MissingModule();
    return;
  }
  SystemMenuEntryR51 action;
  memcpy_P(&action, &systemMenuActionsR51[selected], sizeof(action));
  if (action.setup) action.setup();
  if (action.menu) action.menu();
}


/******************************************
  Self Test
*****************************************/
#if defined(ENABLE_SELFTEST) || defined(OPTION_CLOCKGEN_CALIBRATION)
static void __attribute__((noinline,noclone)) configureDiagnosticClock() {
  setFixedClockPlls();
  clockgen.set_freq(400000000ULL, SI5351_CLK0);
  clockgen.set_freq(100000000ULL, SI5351_CLK1);
  clockgen.set_freq(307200000ULL, SI5351_CLK2);
  clockgen.output_enable(SI5351_CLK1, 1);
  clockgen.output_enable(SI5351_CLK2, 1);
  clockgen.output_enable(SI5351_CLK0, 1);
}
#endif

#ifdef ENABLE_SELFTEST
// Check if given pin number is one of pins 2-9, 14-17, 22-37, 42-49, 54-69
bool isPin_2t9_14t17_22t37_42t49_54t69(byte pinNumber) {
  // The eligible ranges are four-pin groups, except groups 2, 4, 9 and 12.
  const byte group = byte(pinNumber - 2) >> 2;
  return group < 17 && group != 2 && group != 4 && group != 9 && group != 12;
}

static void showPinLabelR42(byte pin, bool newline) __attribute__((noinline));
static void showPinLabelR42(byte pin, bool newline) {
  if (54 <= pin && pin <= 69) {
    print_Msg(F("A"));
    if (newline) println_Msg(pin - 54); else print_Msg(pin - 54);
  } else {
    print_Msg(F("D"));
    if (newline) println_Msg(pin); else print_Msg(pin);
  }
}

void selfTest() {
#ifdef ENABLE_VSELECT
  // Set Automatic Voltage Selection to 3V
  setVoltage(VOLTS_SET_3V3);
#endif

  clearAndPrintFlashLine(UI_TEXT("Self Test"));
  printBlankLine();
  println_Msg(UI_TEXT("Remove all Cartridges"));
  println_Msg(UI_TEXT("before continuing!"));
#if (defined(HW3) || defined(HW2))
  println_Msg(UI_TEXT("And turn the EEP switch on."));
#else
  printBlankLine();
#endif
  printBlankLine();
  blankLineAndWaitForButton();
  display_Clear();

  // Test if pin 7 is held high by 1K resistor
  pinMode(7, INPUT);
  printLineAndRefresh(UI_TEXT("Testing 1K resistor "));

  if (!digitalRead(7)) {
    rgbLed(red_color);
    errorLvl = 1;
    println_Msg(FS(SharedFlashText::textError));
    promptAndResetArduino();
  }

  printLineAndRefresh(UI_TEXT("Testing short to GND"));

  // Set pins 2-9, 14-17, 22-37, 42-49, 54-69 to input and activate internal pull-up resistors
  for (byte pinNumber = 2; pinNumber <= 69; pinNumber++) {
    if (isPin_2t9_14t17_22t37_42t49_54t69(pinNumber)) {
      pinMode(pinNumber, INPUT_PULLUP);
    }
  }

  // Tests pins 2-9, 14-17, 22-37, 42-49, 54-69 for short to GND
  for (byte pinNumber = 2; pinNumber <= 69; pinNumber++) {
    if (isPin_2t9_14t17_22t37_42t49_54t69(pinNumber)) {
      if (!digitalRead(pinNumber)) {
        rgbLed(red_color);
        errorLvl = 1;
        print_Msg(UI_SHARED(textErrorPin));
        showPinLabelR42(pinNumber, true);
        promptAndResetArduino();
      }
    }
  }

  printLineAndRefresh(UI_TEXT("Testing short between pins"));

  // Test for short between pins 2-9, 14-17, 22-37, 42-49, 54-69
  for (byte pinNumber = 2; pinNumber <= 69; pinNumber++) {
    if (isPin_2t9_14t17_22t37_42t49_54t69(pinNumber)) {
      pinMode(pinNumber, OUTPUT);
      digitalWrite(pinNumber, LOW);
      for (byte pinNumber2 = 2; pinNumber2 <= 69; pinNumber2++) {
        if (isPin_2t9_14t17_22t37_42t49_54t69(pinNumber2) && (pinNumber != pinNumber2)) {
          pinMode(pinNumber2, INPUT_PULLUP);
          if (!digitalRead(pinNumber2)) {
            rgbLed(red_color);
            errorLvl = 1;
            print_Msg(UI_SHARED(textErrorPin));
            showPinLabelR42(pinNumber, false);
            print_Msg(F(" + "));
            showPinLabelR42(pinNumber2, true);
            promptAndResetArduino();
          }
        }
      }
      pinMode(pinNumber, INPUT_PULLUP);
    }
  }

  println_Msg(UI_TEXT("Testing Clock Generator"));
  initializeClockOffset();
  if (!i2c_found) {
    rgbLed(red_color);
    errorLvl = 1;
    println_Msg(UI_TEXT("Error: Clock Generator"));
    println_Msg(FS(SharedFlashText::textClockGeneratorNotFound + sizeof("Clock Generator ") - 1));
    promptAndResetArduino();
  } else {
    //clockgen.set_correction(cal_factor, SI5351_PLL_INPUT_XO);
    configureDiagnosticClock();
  }

  printBlankLine();
  println_Msg(UI_TEXT("All tests passed."));
  promptAndResetArduino();
}
#endif

/******************************************
  About Screen
*****************************************/
// Info Screen
void aboutScreen() {
  clearAndPrintFlashLine(UI_TEXT("Cartridge Reader"));
  println_Msg(UI_TEXT("github.com/sanni"));
  print_Msg(UI_TEXT("2025 FW "));
  println_Msg(FS(FSTRING_VERSION));
  printBlankLine();
  printBlankLine();
  printBlankLine();
  printBlankLine();
  // Prints string out of the common strings array either with or without newline
  showPressButtonAndUpdate();
#ifdef PC_MENU
  reportControlMode(F("about"));
  PcLink::menuReady();
#endif

  while (1) {

#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
    uint8_t b;
#ifdef PC_MENU
    if (pcMenuInputReady()) {
      int key = readPcMenuByte();
      if (key == 'l' || key == 'L')
        b = 4;
      else if (key == ' ' || key == 'd')
        b = 3;
      else {
        PcLink::menuReady();
        continue;
      }
    } else
#endif
      b = checkButton();

    // if the button is pressed super long
    if (b == 4) {
      clearAndRefreshFlashLine(F("Resetting folder..."));
      delay(2000);
      foldern = 0;
      storeDumpFolderNumber(foldern);
    }
    if (b == 1 || b == 3 || b == 4) {
      resetArduino();
    }
#elif defined(ENABLE_SERIAL)
    wait_serial();
    resetArduino();
#endif
  }
}

/******************************************
  Progressbar
*****************************************/
static void updateProgressDisplay(bool refreshPanel) {
#ifdef PC_MENU
  if (PcLink::usingPcStorage()) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
    if (refreshPanel) display.updateDisplay();
#endif
#ifdef ENABLE_SERIAL
    PcConsole.flush();
#endif
    return;
  }
#endif
  updateDisplay(false, refreshPanel);
}

// Refresh only the reader's physical display. Do not flush PcConsole while
// UART0 carries raw 2 Mbps retry frames and the final N64 handoff exchange.
static void updateProgressDisplayLocal() {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.updateDisplay();
#endif
}

static void progressbarMessage(const __FlashStringHelper* message, bool newline, bool reportToPc) {
  if (reportToPc) {
    if (newline) println_Msg(message);
    else print_Msg(message);
    return;
  }
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(message);
  if (newline) display.advanceDisplayRow();
#endif
}

void draw_progressbar(uint32_t processed, uint32_t total) {
  draw_progressbar(processed, total, true);
}

void draw_progressbar(uint32_t processed, uint32_t total, bool reportToPc) {
  draw_progressbar(processed, total, reportToPc, false);
}

// The same cached thresholds serve the legacy and SD fast progress paths.
static uint8_t progressPrevious;
static uint32_t progressCachedTotal, progressUnit, progressNextThreshold;

#if OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && ((defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST))
// Physical PCE/WS ROM progress only. Other cores, PC storage and HW5
// retain the original cadence. The display buffer and log still receive
// every progress character, including skipped panel refreshes.
static bool pceWsPhysicalSdProgress() {
  if (PcLink::usingPcStorage()) return false;
#if defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST
  if (mode == CORE_PCE) return true;
#endif
#if defined(ENABLE_WS) && OPTION_WS_ROM_FAST
  if (mode == CORE_WS) return true;
#endif
  return false;
}
#endif

void draw_progressbar(uint32_t processed, uint32_t total, bool reportToPc, bool sparsePanel) {
  uint8_t current, i;
  uint8_t& previous = progressPrevious;
  uint32_t& cachedTotal = progressCachedTotal;
  uint32_t& unit = progressUnit;
  uint32_t& nextThreshold = progressNextThreshold;
  uint8_t steps = 20;

  // Reset and changed-size paths share the cached threshold calculation.
  if (processed == 0) previous = 0;
  if (processed == 0 || cachedTotal != total) {
    cachedTotal = total;
    unit = total / steps;
    if (!unit) unit = 1;
    nextThreshold = previous ? unit * (previous + 1UL) : unit;
  }
  if (processed == 0) {
    progressbarMessage(F("["), false, reportToPc);
    if (reportToPc) {
#if OPTION_PCE_WS_SD_PHASE46 && OPTION_PCE_WS_SD_PHASE45 && OPTION_SD_ROM_SPARSE_PROGRESS && defined(HW3) && !defined(ENABLE_LCD) && defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST
      updateProgressDisplay(!sdProgressDeferShortPceEdge(processed, total,
          mode == CORE_PCE && !PcLink::usingPcStorage(), sparsePanel));
#else
      updateProgressDisplay(true);
#endif
    } else updateProgressDisplayLocal();
    return;
  }
  current = previous;
  if (processed >= total) {
    current = steps;
  } else {
    while (current < steps && processed >= nextThreshold) {
      ++current;
      nextThreshold += unit;
    }
  }

  //Draw "*" if needed
  if (current > previous) {
    for (i = previous; i < current; i++) {
      // steps are 20, so 20 - 1 = 19.
      if (i == (19)) {
        //If end of progress bar, finish progress bar by drawing "]"
        progressbarMessage(F("]"), true, reportToPc);
      } else {
        progressbarMessage(F("*"), false, reportToPc);
      }
    }
    // Keep every PC/log progress update; defer only the panel transfer.
    bool refreshPanel =
#if OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && ((defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST))
        sparsePanel && total <= 524288UL && pceWsPhysicalSdProgress()
            ? sdProgressShortPanelDue(previous, current, steps, true)
            :
#endif
        sdProgressPanelDue(previous, current, steps, sparsePanel);
#if OPTION_PCE_WS_SD_PHASE46 && OPTION_PCE_WS_SD_PHASE45 && OPTION_SD_ROM_SPARSE_PROGRESS && defined(HW3) && !defined(ENABLE_LCD) && defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST
    // The final bracket is still emitted and logged. The following
    // compareCRCWithSource/compareCRC draws it with the CRC32 screen.
    if (sdProgressDeferShortPceEdge(processed, total,
          mode == CORE_PCE && !PcLink::usingPcStorage(), sparsePanel))
      refreshPanel = false;
#endif
    //update previous "*" status
    previous = current;
    //Update display
    if (reportToPc) updateProgressDisplay(refreshPanel);
    else updateProgressDisplayLocal();
  }
}

// Physical HW3 OLED ROM dumps share the four-step panel cadence.
// Preserve the earlier connected-SD policy on other boards; PC storage
// still renders each reported step. Short PCE/WS exceptions remain below.
static bool sdRomSparsePanel() {
#if OPTION_SD_ROM_SPARSE_PROGRESS
#if defined(HW3) && defined(ENABLE_OLED) && !defined(ENABLE_LCD)
  return !PcLink::usingPcStorage();
#else
  return sdVerifyFastDisplay()
#if OPTION_PCE_WS_SD_PHASE45 && defined(HW3) && !defined(ENABLE_LCD) && ((defined(ENABLE_PCE) && OPTION_PCE_ROM_FAST) || (defined(ENABLE_WS) && OPTION_WS_ROM_FAST))
      || pceWsPhysicalSdProgress()
#endif
      ;
#endif
#else
  return false;
#endif
}

// Keep all console/log progress marks; only defer OLED/LCD refresh.
static void __attribute__((noinline)) drawSdRomProgress(uint32_t processed, uint32_t total) {
  // Most sectors do not emit a new star. Avoid checking PC/display mode
  // and calling the full progress renderer on those sectors.
  if (!sdProgressUpdateDue(processed, total, progressCachedTotal,
                           progressPrevious, progressNextThreshold)) return;
  draw_progressbar(processed, total, true, sdRomSparsePanel());
}

/******************************************
  RTC Module
*****************************************/
#ifdef ENABLE_RTC
#if defined(DS3231)
RTC_DS3231 rtc;
#elif defined(DS1307)
RTC_DS1307 rtc;
#endif

// Start Time
void RTCStart() {
  // Start RTC
  if (!rtc.begin()) {
    abort();
  }

  // RTC_DS1307 does not have lostPower()
#if defined(DS3231)
  // Set RTC Date/Time of Sketch Build if it lost battery power
  // After initial setup it would have lost battery power ;)
  if (rtc.lostPower()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
#endif
}

// Set Date/Time Callback Funtion
// Callback for file timestamps
void dateTime(uint16_t* date, uint16_t* time) {
  DateTime now = rtc.now();

  // Return date using FAT_DATE macro to format fields
  *date = FAT_DATE(now.year(), now.month(), now.day());

  // Return time using FAT_TIME macro to format fields
  *time = FAT_TIME(now.hour(), now.minute(), now.second());
}


/******************************************
  RTC Time Stamp Setup
  Call in any other script
*****************************************/
// Format a Date/Time stamp
char* RTCStamp(char time[21]) {
  // Set a format
  memcpy(time, "DDMMMYYYY hh:mm:ssAP", 21);

  // Get current Date/Time
  return rtc.now().toString(time);
}
#endif

/******************************************
   Clockgen Calibration
 *****************************************/
#ifdef OPTION_CLOCKGEN_CALIBRATION
int32_t cal_factor = 0;
int32_t old_cal = 0;
int32_t cal_offset = 100;

void clkcal() {
  // Adafruit Clock Generator
  // last number is the clock correction factor which is custom for each clock generator
  cal_factor = readClockOffset();

  clearAndPrintFlash(F("Read correction: "));
  println_Msg(String(cal_factor));
  display_Update();
  fixedDelayMs<500>();

  if (cal_factor > INT32_MIN) {
    i2c_found = clockgen.init(SI5351_CRYSTAL_LOAD_8PF, 0, cal_factor);
  } else {
    i2c_found = clockgen.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0);
    cal_factor = 0;
  }

  if (!i2c_found) {
    showClockGeneratorMissing();
  }

  //clockgen.set_correction(cal_factor, SI5351_PLL_INPUT_XO);
  configureDiagnosticClock();

  // Frequency Counter
  fixedDelayMs<500>();
  FreqCount.begin(1000);

  while (1) {
    if (old_cal != cal_factor) {
#ifdef ENABLE_GLOBAL_LOG
      dont_log = true;
#endif
      clearAndRefreshFlashLine(F("Adjusting..."));
#ifdef ENABLE_GLOBAL_LOG
      dont_log = false;
#endif
      clockgen.set_correction(cal_factor, SI5351_PLL_INPUT_XO);
      setFixedClockPlls();
      clockgen.pll_reset(SI5351_PLLA);
      clockgen.pll_reset(SI5351_PLLB);
      clockgen.set_freq(400000000ULL, SI5351_CLK0);
      clockgen.set_freq(100000000ULL, SI5351_CLK1);
      clockgen.set_freq(307200000ULL, SI5351_CLK2);
      old_cal = cal_factor;
      fixedDelayMs<500>();
    } else {
      clockgen.update_status();
      while (clockgen.dev_status.SYS_INIT == 1) {
      }

      if (FreqCount.available()) {
        float count = FreqCount.read();
#ifdef ENABLE_GLOBAL_LOG
        dont_log = true;
#endif
        clearAndPrintFlashLine(UI_TEXT("Clock Calibration"));
        print_Msg(UI_TEXT("Freq:   "));
        print_Msg(count);
        println_Msg(F("Hz"));
        print_Msg(UI_TEXT("Correction:"));
        println_Msg(String(cal_factor));
        print_Msg(UI_TEXT("Step:"));
        print_Msg(cal_offset);
        printBlankLine();
#ifdef ENABLE_BUTTON2
        println_Msg(UI_TEXT("(Hold button to save)"));
        printBlankLine();
        println_Msg(UI_TEXT("Decrease     Increase"));
#else
#ifdef ENABLE_ROTARY
        println_Msg(UI_TEXT("Rotate to adjust Frequency"));
        println_Msg(UI_TEXT("Press to change step width"));
        println_Msg(UI_TEXT("Hold to save"));
#else
        println_Msg(UI_TEXT("Click/dbl to adjust"));
#endif
#endif
        display_Update();
#ifdef ENABLE_GLOBAL_LOG
        dont_log = false;
#endif
      }
#ifdef ENABLE_BUTTON2
      // get input button
      uint8_t a = checkButton1();
      uint8_t b = checkButton2();

      // if the cart readers input button is pressed shortly
      if (a == 1) {
        old_cal = cal_factor;
        cal_factor -= cal_offset;
      }
      if (b == 1) {
        old_cal = cal_factor;
        cal_factor += cal_offset;
      }

      // if the cart readers input buttons is double clicked
      if (a == 2) {
        cal_offset /= 10L;
        if (cal_offset < 1) {
          cal_offset = 100000000L;
        }
      }
      if (b == 2) {
        cal_offset *= 10L;
        if (cal_offset > 100000000L) {
          cal_offset = 1;
        }
      }

      // if the cart readers input button is pressed long
      if (a == 3) {
        savetofile();
      }
      if (b == 3) {
        savetofile();
      }
#else
      //Handle inputs for either rotary encoder or single button interface.
      uint8_t a = checkButton();

      if (a == 1) {  //clockwise rotation or single click
        old_cal = cal_factor;
        cal_factor += cal_offset;
      }

      if (a == 2) {  //counterclockwise rotation or double click
        old_cal = cal_factor;
        cal_factor -= cal_offset;
      }

      if (a == 3) {  //button short hold
        cal_offset *= 10L;
        if (cal_offset > 100000000L) {
          cal_offset = 1;
        }
      }

      if (a == 4) {  //button long hold
        savetofile();
      }
#endif
    }
  }
}

void savetofile() {
  clearAndPrintFlashLine(UI_TEXT("Saving..."));
  println_Msg(String(cal_factor));
  display_Update();
  delay(2000);

  if (!myFile.open("/snes_clk.txt", O_WRITE | O_CREAT | O_TRUNC)) {
    fatalSdError();
  }
  // Write calibration factor to file
  myFile.print(cal_factor);

  // Close the file:
  closeAndShowDone();
  fixedDelayMs<1000>();
  resetArduino();
}
#endif

#if defined(OPTION_CLOCKGEN_CALIBRATION) || defined(OPTION_CLOCKGEN_USE_CALIBRATION)

int32_t readClockOffset() {
  FsFile clock_file;
  if (!clock_file.open("/snes_clk.txt", O_READ)) {
    return INT32_MIN;
  }

  char clock_buf[12] = {};
  int8_t read = clock_file.read(clock_buf, 11);
  clock_file.close();
  if ((read == -1) || ((read == 11) && (clock_buf[0] != '-'))) {
    return INT32_MIN;
  }

  for (uint8_t i = 0; i < 12; i++) {
    if (clock_buf[i] != '-' && clock_buf[i] < '0' && clock_buf[i] > '9') {
      if ((i == 0) || ((i == 1) && (clock_buf[0] == '-'))) {
        return INT32_MIN;
      } else {
        clock_buf[i] = 0;
        break;
      }
    }
  }

  return atol(clock_buf);
}
#endif

int32_t initializeClockOffset() {
#ifdef OPTION_CLOCKGEN_USE_CALIBRATION
  int32_t clock_offset = readClockOffset();
  if (clock_offset > INT32_MIN) {
    i2c_found = clockgen.init(SI5351_CRYSTAL_LOAD_8PF, 0, clock_offset);
  } else {
    i2c_found = clockgen.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0);
    FsFile clock_file;
    if (clock_file.open("/snes_clk.txt", O_WRITE | O_CREAT | O_TRUNC)) {
      clock_file.write("0", 1);
      clock_file.close();
    }
  }
  return clock_offset;
#else
  // last number is the clock correction factor which is custom for each clock generator
  i2c_found = clockgen.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0);
  return 0;
#endif
}

/******************************************
   Setup
 *****************************************/
void setup() {
  // Set Button Pin PG2 to Input
  DDRG &= ~(1 << 2);
  // Set pin PD7 to Input by default (e.g. HW1-3 have button connected to PD7)
  DDRD &= ~(1 << 7);

#ifdef ENABLE_VSELECT
  #ifdef ENABLE_ROTARY // e.g. HW5, HW4
  /**
   * VSELECT uses pin PD7 when ROTARY is enabled (PD3 is used)
   * Set LED Pin PD7 to Output
   **/
  DDRD |= (1 << 7);
  #else /* !defined(ENABLE_ROTARY) */
  /**
   * VSELECT uses pin PD3 when ROTARY is NOT enabled (PD3 is NOT used)
   * Set ROTARY Pin PD3 to Output
   **/
  DDRD |= (1 << 3);
  #endif /* ENABLE_ROTARY */
#else  /* !defined(ENABLE_VSELECT) */
  #ifdef HW5
  /**
   * HW5 has status LED connected to PD7
   * Set LED Pin PD7 to Output
   **/
  DDRD |= (1 << 7);
  PORTD |= (1 << 7);
  #endif /* HW5 */
#endif /* ENABLE_VSELECT */

  standaloneBootCapture();

  // Set power to low to protect carts
  setVoltage(VOLTS_SET_3V3);

#if defined(ENABLE_3V3FIX)
  // Set clock high during setup
  setClockScale(CLKSCALE_16MHZ);
  fixedDelayMs<10>();
#endif /* ENABLE_3V3FIX */

#if !defined(ENABLE_SERIAL) && defined(ENABLE_UPDATER)
  ClockedSerial.begin(UPD_BAUD);
  printVersionToSerial();
  ClockedSerial.flush();
#endif /* ENABLE_UPDATER */

  // Read current folder number out of the EEPROM
  loadDumpFolderNumber();
  if (foldern < 0) {
    foldern = 0;
    storeDumpFolderNumber(foldern);
  }

#ifdef ENABLE_LCD
  display.begin();
  display.setContrast(40);
  display.setFont(readerFont);
#endif /* ENABLE_LCD */

#ifdef ENABLE_NEOPIXEL
  pixels.begin();
  setColor_RGB(0, 0, 100);

  // Set TX0 LED Pin(PE1) to Output for status indication during flashing for HW4
#if !(defined(ENABLE_SERIAL) || defined(HW5))
  DDRE |= (1 << 1);
#endif /* ENABLE_SERIAL */
#else  /* !ENABLE_NEOPIXEL */
#ifndef ENABLE_LCD
#ifdef ENABLE_CA_LED
  // Turn LED off
  digitalWrite(12, 1);
  digitalWrite(11, 1);
  digitalWrite(10, 1);
#endif /* ENABLE_CA_LED */
  // Configure 4 Pin RGB LED pins as output
  DDRB |= (1 << DDB6);  // Red LED (pin 12)
  DDRB |= (1 << DDB5);  // Green LED (pin 11)
  DDRB |= (1 << DDB4);  // Blue LED (pin 10)
#endif /* ENABLE_LCD */
#endif /* ENABLE_NEOPIXEL */

#ifdef ENABLE_RTC
  // Start RTC
  RTCStart();

  // Set Date/Time Callback Funtion
  SdFile::dateTimeCallback(dateTime);
#endif /* ENABLE_RTC */

#ifdef ENABLE_OLED
  display.begin();
  //isplay.setContrast(40);
  display.setFont(readerFont);
#endif /* ENABLE_OLED */

#ifdef ENABLE_SERIAL
  // PcConsole Begin
  PcConsole.begin(9600);
  // LED Error
  rgbLed(blue_color);
#endif /* ENABLE_SERIAL */

  // Init SD card
  if (!sd.begin(SS)) {
    display_Clear();
#ifdef ENABLE_VSELECT
    print_STR(sd_error_STR, 1);
    printBlankLine();
    println_Msg(UI_TEXT("Press button to enable 5V for"));
    println_Msg(UI_TEXT("  updating firmware..."));
    updateDisplayAndWait();
    display_Clear();
    setVoltage(VOLTS_SET_5V);  // Set voltage high for flashing
    println_Msg(UI_TEXT(" ======== UPDATE MODE ======== "));
    println_Msg(UI_TEXT("Waiting for update..."));
    printBlankLine();
    println_Msg(UI_TEXT("Press button to cancel/restart."));
    updateDisplayAndWait();
    resetArduino();
#else  /* !ENABLE_VSELECT */
    println_Msg(UI_TEXT("SD INIT"));
    print_Msg(UI_TEXT("Code: "));
    print_Msg(sd.physicalErrorCode(), HEX);
    print_Msg(UI_TEXT(" Data: "));
    println_Msg(sd.physicalErrorData(), HEX);
    _print_FatalError();
#endif /* ENABLE_VSELECT */
  }

#if defined(ENABLE_CONFIG)
  configInit();
#if defined(ENABLE_GLOBAL_LOG)
  loggingEnabled = !!configGetLong(F("oscr.logging"), 1);
#endif /*ENABLE_CONFIG*/

  // Change LCD background if config specified
#ifdef ENABLE_NEOPIXEL
  setColor_RGB(0, 0, 100);
#endif /* ENABLE_NEOPIXEL */
#endif /* ENABLE_CONFIG */

#ifdef ENABLE_GLOBAL_LOG
  // Physical SD keeps upstream logging.  In PC mode the host builds the
  // companion TXT; opening a second streamed PC file corrupts ROM transfer.
  if (!PcLink::usingPcStorage()) {
    if (!myLog.open("OSCR_LOG.txt", O_RDWR | O_CREAT | O_APPEND)) {
      fatalSdError();
    }

    // Start new log if file is too big
    loadDumpFolderNumber();
    if ((myLog.fileSize() > 262144) && (foldern < 9999) && (foldern > 0)) {
      formatText_P(folder, sizeof(folder), PSTR("OSCR_LOG_%d.txt"), foldern);
      advanceDumpFolderNumber();
      myLog.rename(folder);
      myLog.close();
#if OPTION_SD_LOG_BULK && OPTION_SD_LOG_INCREMENTAL
      sdLogScanCache.reset();
#endif
      if (!myLog.open("OSCR_LOG.txt", O_RDWR | O_CREAT | O_APPEND)) {
        fatalSdError();
      }
    }
  }

  printBlankLine();
#if defined(HW1)
  print_Msg(UI_TEXT("OSCR HW1"));
#elif defined(HW2)
  print_Msg(UI_TEXT("OSCR HW2"));
#elif defined(HW3)
  print_Msg(UI_TEXT("OSCR HW3"));
#elif defined(HW4)
  print_Msg(UI_TEXT("OSCR HW4"));
#elif defined(HW5)
  print_Msg(UI_TEXT("OSCR HW5"));
#elif defined(SERIAL_MONITOR)
  print_Msg(UI_TEXT("OSCR PcConsole"));
#endif /* HWn */
  print_Msg(FS(FSTRING_SPACE));
  println_Msg(FS(FSTRING_VERSION));
#endif /* ENABLE_GLOBAL_LOG */

  // Turn status LED on
  statusLED(true);

#if defined(ENABLE_3V3FIX)
  setClockScale(CLKSCALE_8MHZ);  // Set clock back to low after setup
#endif                           /* ENABLE_3V3FIX */

  standaloneBootReady();
  // Start menu system
  mainMenu();
}

/******************************************
   Common I/O Functions
 *****************************************/
// Switch data pins to write
void dataOut() {
  DDRC = 0xFF;
}

// Switch data pins to read
void dataIn() {
  // Set to Input and activate pull-up resistors
  DDRC = 0x00;
  // Pullups
  PORTC = 0xFF;
}

/******************************************
   Helper Functions
 *****************************************/
// Set RGB color
void setColor_RGB(byte r, byte g, byte b) {
#if defined(ENABLE_NEOPIXEL)
#if defined(ENABLE_3V3FIX)
  if (clock == CS_8MHZ) return;
#endif
  // Dim Neopixel LEDs
  if (r >= 100) r = 100;
  if (g >= 100) g = 100;
  if (b >= 100) b = 100;

  pixels.clear();

#if defined(ENABLE_CONFIG)
  uint8_t lcdConfColor = configGetLong(F("lcd.confColor"));

  if (lcdConfColor > 0) {
    uint8_t lcdRed = configGetLong(F("lcd.red"));
    uint8_t lcdGreen = configGetLong(F("lcd.green"));
    uint8_t lcdBlue = configGetLong(F("lcd.blue"));

    pixels.setPixelColor(0, pixels.Color(lcdGreen, lcdRed, lcdBlue));
  } else {
    pixels.setPixelColor(0, pixels.Color(OPTION_LCD_BG_COLOR));
  }
#else  /* !ENABLE_CONFIG */
  pixels.setPixelColor(0, pixels.Color(OPTION_LCD_BG_COLOR));
#endif /* ENABLE_CONFIG */
  pixels.setPixelColor(1, pixels.Color(g, r, b));
  pixels.setPixelColor(2, pixels.Color(g, r, b));
  pixels.show();
#elif defined(ENABLE_CA_LED)
  // Set color of analog 4 Pin common anode RGB LED
  analogWrite(12, 255 - r);
  analogWrite(11, 255 - g);
  analogWrite(10, 255 - b);
#else
  // Set color of analog 4 Pin common cathode RGB LED
  analogWrite(12, r);
  analogWrite(11, g);
  analogWrite(10, b);
#endif
}

// Extract ASCII printable characters from input, collapsing underscores and spaces.
// Use when extracting titles from cartridges, to build a rom title.
byte buildRomName(char* output, const byte* input, byte length) {
  byte input_char;
  byte output_len = 0;
  for (byte i = 0; i < length; i++) {
    input_char = input[i];
    if (isprint(input_char) && !strchr_P(forbiddenFileNameChars, input_char)) {
      output[output_len++] = input_char;
    } else {
      if (output_len == 0 || output[output_len - 1] != '_') {
        output[output_len++] = '_';
      }
    }
  }
  while (
    output_len && (output[output_len - 1] == '_' || output[output_len - 1] == ' ')) {
    output_len--;
  }
  output[output_len] = 0;
  return output_len;
}

// Converts a progmem array into a ram array
void convertPgm(const char* const pgmOptions[], byte numArrays) {
  for (int i = 0; i < numArrays; i++) {
    strlcpy_P(menuOptions[i], (char*)pgm_read_word(&(pgmOptions[i])), 20);
  }
}

// DB misses stop Auto and signal an error without condemning an unknown ROM.
static void signalReaderError() {
  standaloneError();
  errorLvl = 1;
  rgbLed(red_color);
  display_Update();
}

// All print_Error overloads (including PackedUi) end here. Keep the
// flag sticky through a later DB miss or a successful ROM lookup.
void _print_Error(void) {
  sd.dumpError();
  signalReaderError();
}

void print_Error(const __FlashStringHelper* errorMessage) {
  println_Msg(errorMessage);
  _print_Error();
}

void print_Error(byte errorMessage) {
  print_STR(errorMessage, 1);
  _print_Error();
}

void print_Error(int errorMessage) {
  print_STR(errorMessage, 1);
  _print_Error();
}

void _print_FatalError(void) {
  promptAndResetArduino();
}

void print_FatalError(const __FlashStringHelper* errorMessage) {
  print_Error(errorMessage);
  _print_FatalError();
}

void print_FatalError(byte errorMessage) {
  print_Error(errorMessage);
  _print_FatalError();
}

void wait() {
  sd.finishDump();
  if (standaloneWait()) return;
  // Switch status LED off
  statusLED(false);
#if defined(ENABLE_LCD)
  wait_btn();
#elif defined(ENABLE_OLED)
  wait_btn();
#elif defined(ENABLE_SERIAL)
  wait_serial();
#endif
}

#ifdef ENABLE_GLOBAL_LOG
// Copies the last part of the current log file to the dump folder
#if OPTION_SD_LOG_BULK
static void restoreSdLogPositionP49(uint32_t length, const __FlashStringHelper* error) __attribute__((noinline,noclone));
static void restoreSdLogPositionP49(uint32_t length, const __FlashStringHelper* error) {
  myLog.seekSet(length);
  print_Error(error);
}
#endif

void save_log() {
  if (PcLink::usingPcStorage() || !loggingEnabled || !myLog) return;
  PcLink::writeDumpTimestamp(myLog, FS(SharedFlashText::textDumpFinished), PcLink::hostTime());
#if OPTION_SD_LOG_BULK
  const bool profileLog = OPTION_VERBOSE_PROFILE && PcLink::connected();
  const uint32_t scanStarted = profileLog ? micros() : 0;
  if (!myLog.sync()) {
#if OPTION_SD_LOG_INCREMENTAL
    sdLogScanCache.reset();
#endif
    print_Error(UI_TEXT("SD log sync failed"));
    return;
  }
  const uint32_t logLength = myLog.fileSize();
  uint32_t copyStart = 0, scanBytes = logLength;
#if OPTION_SD_LOG_INCREMENTAL
  const bool scanned = sdLogFindStartCached(myLog, sdBuffer, logLength, copyStart,
                                           sdLogScanCache, scanBytes);
#else
  const bool scanned = sdLogFindStart(myLog, sdBuffer, logLength, copyStart);
#endif
  if (!scanned) {
    restoreSdLogPositionP49(logLength, F("SD log scan failed"));
    return;
  }
  const uint32_t scanUs = profileLog ? micros() - scanStarted : 0;
  const uint32_t copyStarted = profileLog ? micros() : 0;
  if (!sd.chdir(folder)) {
    restoreSdLogPositionP49(logLength, F("SD log directory failed"));
    return;
  }
  setOutputFileName(romName, "txt");
  if (!openNamedOutputFile()) {
    fatalSdError();
    return;
  }
  const bool copied = sdLogCopy(myLog, myFile, sdBuffer, copyStart, logLength);
  closeCurrentFile();
  if (!copied) {
    restoreSdLogPositionP49(logLength, F("SD log copy failed"));
    return;
  }
  if (profileLog) {
    const uint32_t copyUs = micros() - copyStarted;
    pcPrintSdMetric(F("[SD log bulk] scan_bytes="), scanBytes);
    pcPrintSdMetric(F(" copy_bytes="), logLength - copyStart);
    pcPrintSdMetric(F(" scan_us="), scanUs);
    pcPrintSdMetricLine(F(" copy_us="), copyUs);
  }
#else
  myLog.flush();
  // Last found position
  uint64_t lastPosition = 0;

  // Go to first line of log
  myLog.rewind();

  // Find location of OSCR string to determine start of current log
  char tempStr[5];
  while (myLog.available()) {
    // Read first 4 chars of line
    tempStr[0] = myLog.read();

    // Check if it's an empty line
    if (tempStr[0] == '\r') {
      // skip \n
      myLog.read();
    } else {
      // Read more lines
      tempStr[1] = myLog.read();
      tempStr[2] = myLog.read();
      tempStr[3] = myLog.read();
      tempStr[4] = '\0';
      char str_buf;

      // Skip rest of line
      while (myLog.available()) {
        str_buf = myLog.read();

        //break out of loop if CRLF is found
        if (str_buf == '\r') {
          myLog.read();  //dispose \n because \r\n
          break;
        }
      }

      // If string is OSCR remember position in file and test if it's the lastest log entry
      if (strncmp(tempStr, "OSCR", 4) == 0) {
        // Check if current position is newer as old position
        if (myLog.position() > lastPosition) {
          lastPosition = myLog.position();
        }
      }
    }
  }
  // Go to position of last log entry
  myLog.seek(lastPosition >= 16 ? lastPosition - 16 : 0);

  // Copy log from there to dump dir
  sd.chdir(folder);
  setOutputFileName(romName, "txt");
  if (!openNamedOutputFile()) {
    fatalSdError();
  }

  while (myLog.available()) {
    if (myLog.available() >= 512) {
      for (word i = 0; i < 512; i++) {        sdBuffer[i] = myLog.read();
      }
      writeSdBufferBlock();
    } else {
      int i = 0;
      for (; i < 512 && myLog.available(); i++) {
        sdBuffer[i] = myLog.read();
      }
      writeFromSdBuffer(i);
    }
  }
  // Close the file:
  closeCurrentFile();
#endif
}
#endif

#ifdef ENABLE_GLOBAL_LOG
void println_Log(const __FlashStringHelper* string) {
  if (!PcLink::usingPcStorage()) myLog.println(string);
}
#else
void println_Log(const __FlashStringHelper*) {}
#endif

#ifdef ENABLE_GLOBAL_LOG
bool shouldWriteDisplayLog() {
  return !dont_log && loggingEnabled && !PcLink::usingPcStorage();
}
#endif

void print_Msg(const __FlashStringHelper* string) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(string);
#endif
#ifdef ENABLE_SERIAL
  pcPrintFlash(string);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.print(string);
#endif
}

#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
void printWrappedDisplayText(const char* text) {
  while (*text) {
    if (display.tx >= 122) {
      if (display.ty + 8 > 56) break;
      display.advanceDisplayRow();
    }
    display.print(*text++);
  }
}
#endif

void print_Msg(const char myString[]) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  printWrappedDisplayText(myString);
#endif
#ifdef ENABLE_SERIAL
  PcConsole.print(myString);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.print(myString);
#endif
}

void print_Msg(unsigned long message, int outputFormat);
void print_Msg(long unsigned int message) {
  print_Msg(message, DEC);
}
void print_Msg(byte message, int outputFormat) {
  print_Msg(static_cast<unsigned long>(message), outputFormat);
}

void print_Msg(word message, int outputFormat) {
  print_Msg(static_cast<unsigned long>(message), outputFormat);
}

void print_Msg(int message, int outputFormat) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(message, outputFormat);
#endif
#ifdef ENABLE_SERIAL
  PcConsole.print(message, outputFormat);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.print(message, outputFormat);
#endif
}

void print_Msg(long unsigned int message, int outputFormat) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(message, outputFormat);
#endif
#ifdef ENABLE_SERIAL
  PcConsole.print(message, outputFormat);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.print(message, outputFormat);
#endif
}

void print_Msg(String string) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(string);
#endif
#ifdef ENABLE_SERIAL
  PcConsole.print(string);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.print(string);
#endif
}

void print_Msg_PaddedHexByte(byte message) {
  if (message < 16) print_Msg(byte(0), HEX);
  print_Msg(message, HEX);
}

void print_Msg_PaddedHex16(word message) {
  print_Msg_PaddedHexByte((message >> 8) & 0xFF);
  print_Msg_PaddedHexByte((message >> 0) & 0xFF);
}

void print_Msg_PaddedHex32(unsigned long message) {
  print_Msg_PaddedHex16((word)(message >> 16));
  print_Msg_PaddedHex16((word)message);
}
void println_Msg(String string) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(string);
  display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  PcConsole.println(string);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.println(string);
#endif
}

void println_Msg(byte message, int outputFormat) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(message, outputFormat);
  display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  PcConsole.println(message, outputFormat);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.println(message, outputFormat);
#endif
}

void println_Msg(const char myString[]) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  printWrappedDisplayText(myString);
  display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  pcMenuRamLine(myString);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.println(myString);
#endif
}

void println_Msg(const __FlashStringHelper* string) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(string);
  display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  pcPrintlnFlash(string);
#endif
#ifdef ENABLE_GLOBAL_LOG
  char myBuffer[15];
  strlcpy_P(myBuffer, (char*)string, 15);
  if ((strncmp_P(myBuffer, SharedFlashText::textPressButton, 14) != 0) && (strncmp_P(myBuffer, FSTRING_SELECT_FILE, 10) != 0)) {
    if (shouldWriteDisplayLog()) myLog.println(string);
  }
#endif
}

void println_Msg(long unsigned int message) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.print(message);
  display.advanceDisplayRow();
#endif
#ifdef ENABLE_SERIAL
  PcConsole.println(message);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.println(message);
#endif
}

void printPressButtonPrompt() {
  print_STR(press_button_STR, 1);
}

void printDoneLine() {
  print_STR(done_STR, 1);
}

void printBytesLine() {
  print_STR(_bytes_STR, 1);
}

void printRomSizeLabel() {
  print_Msg(FS(FSTRING_ROM_SIZE));
}

void printCurrentSettingsLine() {
  println_Msg(FS(FSTRING_CURRENT_SETTINGS));
}

void printOkLine() {
  println_Msg(FS(FSTRING_OK));
}

uint8_t chooseMenuOption(const __FlashStringHelper* title, uint8_t count) {
  return question_box(title, menuOptions, count, 0);
}

uint8_t chooseFlashMenuOption(const __FlashStringHelper* title, const char* const options[], uint8_t count) {
  convertPgm(options, count);
  return chooseMenuOption(title, count);
}

void startProgressBar(uint32_t total) {
  draw_progressbar(0, total);
}

void resetStorageDirectory() {
  sd.chdir();
}

void rewindCurrentFile() {
  myFile.seekSet(0);
}

void readSdBuffer128() {
  readIntoSdBuffer(128);
}

void fatalSdError() {
  print_FatalError(sd_error_STR);
}

void fatalCreateFileError() {
  print_FatalError(create_file_STR);
}

void fatalOpenFileError() {
  print_FatalError(open_file_STR);
}

void fatalMissingDatabase() {
  print_FatalError(FS(FSTRING_DATABASE_FILE_NOT_FOUND));
}

void reportVerificationError() {
  print_Error(did_not_verify_STR);
}

void reportMissingFile() {
  print_Error(FS(FSTRING_FILE_DOESNT_EXIST));
}

void changeToStorageRoot() {
  sd.chdir("/");
}

void closeCurrentFile() {
  myFile.close();
}

void readSdBufferBlock() {
  readIntoSdBuffer(512);
}

// Sum one complete existing SD buffer block, with native unsigned-word wrap.
unsigned int __attribute__((noinline)) checksumSdBlock() {
  readSdBufferBlock();
  unsigned int sum = 0;
  for (unsigned int c = 0; c < 512; c++) sum += sdBuffer[c];
  return sum;
}

void writeSdBufferBlock() {
  writeFromSdBuffer(512);
}

bool openSelectedFileForRead() {
  return myFile.open(filePath, O_READ);
}

// Share only matching failure paths. A fatal SD error resets the reader,
// whereas a missing save returns to the original caller after the message.
static void __attribute__((noinline,noclone)) requireSelectedFileForRead() {
  if (!openSelectedFileForRead()) fatalSdError();
}

static bool __attribute__((noinline,noclone)) openSelectedOrReportMissing() {
  if (openSelectedFileForRead()) return true;
  reportMissingFile();
  return false;
}

bool openNamedOutputFile() {
  return myFile.open(fileName, O_RDWR | O_CREAT);
}

// Keep the original error message for each kind of output file.
static void __attribute__((noinline,noclone)) requireOutputOrSdError() {
  if (!openNamedOutputFile()) fatalSdError();
}

static void __attribute__((noinline,noclone)) requireOutputOrCreateError() {
  if (!openNamedOutputFile()) fatalCreateFileError();
}

// This line has a single space, unlike printBlankLine(). Preserve the
// display and log handling of the original Flash-string overload.
#if (defined(ENABLE_MD) + defined(ENABLE_SMS) + defined(ENABLE_N64) + defined(ENABLE_SNES) + defined(ENABLE_VBOY)) >= 2
static void __attribute__((noinline,noclone)) printSpaceLine() {
#else
static inline __attribute__((always_inline)) void printSpaceLine() {
#endif
  println_Msg(FS(FSTRING_SPACE));
}

void printBlankLine() {
  println_Msg(FS(FSTRING_EMPTY));
}


/* Compact shared UI/storage sequences. Keep operation order unchanged. */
void __attribute__((noinline)) appendPathAndShowWritingProgress() {
  appendSelectedFilePath();
  showWritingProgressFilePath();
}

void __attribute__((noinline)) resetStorageAndAppendPath() {
  resetStorageDirectory();
  appendSelectedFilePath();
}

void __attribute__((noinline)) blankLineAndWaitForButton() {
  printBlankLine();
  promptAndWaitForButton();
}

void __attribute__((noinline)) clearAndShowSavingFolder() {
  display_Clear();
  showSavingFolderLine();
}

void __attribute__((noinline)) clearAndShowVerifying() {
  display_Clear();
  showVerifyingAndUpdate();
}

void __attribute__((noinline)) closeAndGreenLed() {
  closeCurrentFile();
  rgbLed(green_color);
}

void __attribute__((noinline)) showVerificationBytesTail() {
  print_Msg(FS(string_bytes4));
  reportVerificationError();
}

/* Fixed-width uppercase hex for byte/word/CRC fields whose values fit their width. */
void __attribute__((noinline)) formatFixedHex(char* dest, uint32_t value, uint8_t digits) {
  dest += digits;
  *dest = '\0';
  while (digits--) {
    const uint8_t nibble = value & 0x0F;
    *--dest = nibble < 10 ? '0' + nibble : 'A' + nibble - 10;
    value >>= 4;
  }
}

void __attribute__((noinline)) browseRootFileWithPathAndClear(const __FlashStringHelper* label) {
  resetFileBrowserToRoot();
  fileBrowser(label);
  appendSelectedFilePath();
  display_Clear();
}

void __attribute__((noinline)) appendSelectedFilePath() {
  if (formatTextPair(filePath, sizeof(filePath), PSTR("%s/%s"), filePath, fileName) >= (int)sizeof(filePath))
    fatalSdError();
}

void __attribute__((noinline)) clearAndRootDirectory() {
  display_Clear();
  changeToStorageRoot();
}

static void showHeaderRetryPrompt() __attribute__((noinline));
static void showHeaderRetryPrompt() {
  printBlankLine();
  printBlankLine();
  printBlankLine();
  println_Msg(UI_SHARED(textPressButtonTo));
}

void __attribute__((noinline)) showRomRevision() {
  print_Msg(FS(FSTRING_REVISION));
  printSmallNumberLine(romVersion);
}

static void showCartIdentityAndSizeLabel() __attribute__((noinline));
static void showCartIdentityAndSizeLabel() {
  display_Clear();
  showRomNameAndSerial();
  showRomRevision();
  printRomSizeLabel();
}

void __attribute__((noinline)) showSavedToFolder() {
  print_Msg(UI_SHARED(textSavedTo));
  print_Msg(folder);
}

void __attribute__((noinline)) showSearchingDatabase() {
  clearAndPrintFlashLine(UI_SHARED(textSearchingDatabase));
}

void __attribute__((noinline)) showRomNameLine() {
  print_Msg(FS(FSTRING_NAME));
  println_Msg(romName);
}

void __attribute__((noinline)) showVerifyingLineAndUpdate() {
  print_STR(verifying_STR, 1);
  display_Update();
}

void __attribute__((noinline)) showChecksumAndUpdate() {
  println_Msg(checksumStr);
  display_Update();
}

void __attribute__((noinline)) showEraseLabelAndUpdate() {
  printAndRefresh(UI_SHARED(textErasing));
}

void __attribute__((noinline)) showClockGeneratorMissing() {
  display_Clear();
  print_FatalError(UI_SHARED(textClockGeneratorNotFound));
}

void __attribute__((noinline)) showNoSramError() {
  display_Clear();
  print_Error(UI_SHARED(textDoesNotHaveSRAM));
}

void __attribute__((noinline)) blankLineAndUpdate() {
  printBlankLine();
  display_Update();
}

void __attribute__((noinline)) showWritingFlashAndUpdate() {
  printLineAndRefresh(UI_SHARED(textWritingFlash));
}

void __attribute__((noinline)) showFileNameAndUpdate() {
  println_Msg(fileName);
  display_Update();
}

static void closeAndShowSaveFolder() __attribute__((noinline));
static void closeAndShowSaveFolder() {
  closeCurrentFile();
  showSavedToFolder();
  printLineAndRefresh(FS(SharedFlashText::pathSeparator));
}

void __attribute__((noinline)) closeAndClearDisplay() {
  closeCurrentFile();
  display_Clear();
}

void showNpEraseWarningP51() {
  println_Msg(UI_SHARED(textAttention));
  println_Msg(UI_SHARED(textThisWillEraseYour));
  println_Msg(UI_SHARED(textNPCartridge));
  printEmptyRamLine();
}

void __attribute__((noinline)) showEraseReproWarning() {
  println_Msg(UI_SHARED(textThisWillEraseYour));
  println_Msg(UI_SHARED(textReproCartridge));
}

void __attribute__((noinline)) showPathEllipsisAndUpdate() {
  print_Msg(filePath);
  printLineAndRefresh(FS(SharedFlashText::ellipsis));
}

void __attribute__((noinline)) showReproCartSizeMb() {
  print_Msg(READ_STATE32(cartSize));
  println_Msg(FS(SharedFlashText::unitMBWithSpace));
}

void __attribute__((noinline)) showFlashIdAndBlank() {
  print_Msg(UI_SHARED(textFlashID));
  println_Msg(flashid_str);
  printBlankLine();
}

void __attribute__((noinline)) showSavingFolderLine() {
  print_STR(saving_to_STR, 0);
  print_Msg(folder);
  println_Msg(UI_SHARED(pathEllipsis));
}

void __attribute__((noinline)) showFatalWriteVerification() {
  println_Msg(FS(SharedFlashText::textError));
  print_Msg(READ_STATE32(writeErrors));
  printBytesLine();
  print_FatalError(did_not_verify_STR);
}

void __attribute__((noinline)) showFlashErasing() {
  display_Update();
  printLineAndRefresh(UI_TEXT("Erasing flash..."));
}

void __attribute__((noinline)) closeBlankAndClear() {
  closeCurrentFile();
  printBlankLine();
  display_Clear();
}

void __attribute__((noinline)) showInvalidChecksumTail() {
  print_Msg(UI_TEXT(" != "));
  println_Msg(checksumStr);
  print_Error(UI_SHARED(textInvalidChecksum));
}

void __attribute__((noinline)) showUnknownFlashIdAndWait() {
  println_Msg(UI_SHARED(textUnknownFlashID));
  printSmallNumberLine(flashid);
  promptAndWaitForButton();
}

void __attribute__((noinline)) showTurnOffPowerAndUpdate() {
  printOkLine();
  printLineAndRefresh(UI_SHARED(textPleaseTurnOffThePower));
}

void __attribute__((noinline)) showRomNameAndSerial() {
  showRomNameLine();
  print_Msg(FS(FSTRING_SERIAL));
  println_Msg(cartID);
}

void __attribute__((noinline)) closeAndShowSramWritten() {
  closeCurrentFile();
  printLineAndRefresh(UI_SHARED(textSRAMWritingFinished));
}

void __attribute__((noinline)) showResettingAndUpdate() {
  display_Clear();
  printAndRefresh(UI_SHARED(textResetting));
}

void __attribute__((noinline)) showFlashingFileAndUpdate() {
  print_STR(flashing_file_STR, 0);
  showPathEllipsisAndUpdate();
}

void __attribute__((noinline)) formatFlashId() {
  formatWordHex(flashid_str, flashid);
}

void __attribute__((noinline)) showVerificationErrorCount(unsigned long errors) {
  print_STR(error_STR, 0);
  print_Msg(errors);
  printBytesLine();
  reportVerificationError();
}

void __attribute__((noinline)) browseRootFileAndClear() {
  filePath[0] = '\0';
  changeToStorageRoot();
  fileBrowser(FS(FSTRING_SELECT_FILE));
  display_Clear();
}

void __attribute__((noinline)) closeAndShowDone() {
  closeCurrentFile();
  showDoneAndUpdate();
}

static void showSelectedWriteFile() __attribute__((noinline));
static void showSelectedWriteFile() {
  clearAndPrintFlashLine(UI_SHARED(textWritingFile));
  println_Msg(filePath);
  showFileNameAndUpdate();
}

void __attribute__((noinline)) showWritingFilePath() {
  print_Msg(UI_SHARED(textWriting));
  showFilePathAndUpdate();
}

void __attribute__((noinline)) showWritingProgressFilePath() {
  println_Msg(UI_SHARED(writingProgress));
  showFilePathAndUpdate();
}

void __attribute__((noinline)) clearAndUpdateDisplay() {
  display_Clear();
  display_Update();
}

void __attribute__((noinline)) showDoneAndUpdate() {
  printDoneLine();
  display_Update();
}

void __attribute__((noinline)) showOkAndUpdate() {
  printOkLine();
  display_Update();
}

void __attribute__((noinline)) showOpenFileErrorAndUpdate() {
  print_STR(open_file_STR, 1);
  display_Update();
}

void __attribute__((noinline)) showVerifyingAndUpdate() {
  print_STR(verifying_STR, 0);
  display_Update();
}

void __attribute__((noinline)) showEraseFailed() {
  println_Msg(UI_SHARED(textNotEmpty));
  print_FatalError(UI_SHARED(textEraseFailed));
}

void __attribute__((noinline)) showErasingAndUpdate() {
  printLineAndRefresh(UI_SHARED(textErasing));
}

void __attribute__((noinline)) showPressButtonAndUpdate() {
  printPressButtonPrompt();
  display_Update();
}

void __attribute__((noinline)) showVerifiedAndUpdate() {
  printLineAndRefresh(UI_SHARED(textVerifiedOK));
}

static void reportSaveVerification(unsigned long errors) __attribute__((noinline));
static void reportSaveVerification(unsigned long errors) {
  if (errors) showVerificationErrorCount(errors);
  else showVerifiedAndUpdate();
}

void __attribute__((noinline)) showBlankCheckAndUpdate() {
  printLineAndRefresh(UI_SHARED(blankCheckProgress));
}

void __attribute__((noinline)) promptAndResetArduino() {
  blankLineAndWaitForButton();
  resetArduino();
}

void __attribute__((noinline)) resetFileBrowserToRoot() {
  filePath[0] = '\0';
  changeToStorageRoot();
}

void __attribute__((noinline)) showFilePathAndUpdate() {
  println_Msg(filePath);
  display_Update();
}

void readerConnectionDisplayRefresh() {
#if defined(ENABLE_LCD) || defined(ENABLE_OLED)
  display.updateDisplay();
#endif
}

static void updateDisplay(bool waitForSerial, bool refreshPanel) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  if (refreshPanel) display.updateDisplay();
#else
  (void)refreshPanel;
#endif
#ifdef ENABLE_SERIAL
  // Progress bars use short, non-newline writes. Push them immediately so the
  // PC UI shows live progress instead of receiving the whole bar at the end.
  PcConsole.flush();
  if (waitForSerial) shortDelayMs(100);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.flush();
#endif
}

void updateDisplayAndWait() {
  display_Update();
  wait();
}

void promptAndWaitForButton() {
  printPressButtonPrompt();
  updateDisplayAndWait();
}

void display_Update() {
  updateDisplay(true, true);
}

void display_Clear() {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.clearDisplay();
  display.setCursor(0, 8);
#endif
#ifdef ENABLE_GLOBAL_LOG
  if (shouldWriteDisplayLog()) myLog.println(FS(FSTRING_EMPTY));
#endif
}

void display_Clear_Slow() {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  display.setDrawColor(0);
  for (byte y = 0; y < 64; y++) {
    display.drawLine(0, y, 128, y);
  }
  display.setDrawColor(1);
  display.setCursor(0, 8);
#endif
}

/******************************************
  RGB LED
*****************************************/
void rgbLed(byte Color) {
#if defined(HW3) && defined(__AVR_ATmega2560__) && defined(ENABLE_CA_LED) && !defined(ENABLE_NEOPIXEL)
  // The eight status colors use only the digital endpoints of analogWrite.
  // Active-low R/G/B on Mega pins 12/11/10 (PB6/5/4). Disconnect the same
  // PWM outputs as digitalWrite and preserve every unrelated port bit.
  static const byte rgbLevels[] PROGMEM = { 0x60, 0x30, 0x20, 0x50, 0x40, 0x10, 0x00, 0x70 };
  if (Color < sizeof(rgbLevels)) {
    const byte levels = pgm_read_byte(rgbLevels + Color);
    const byte saved = SREG;
    cli();
    DDRB |= 0x70;
    TCCR1A &= ~(_BV(COM1B1) | _BV(COM1A1));
    TCCR2A &= ~_BV(COM2A1);
    PORTB = (PORTB & ~0x70) | levels;
    SREG = saved;
  }
#else
  static const byte rgbChannels[] PROGMEM = { 0x04, 0x01, 0x05, 0x02, 0x06, 0x03, 0x07, 0x00 };
  if (Color < sizeof(rgbChannels)) {
    byte channels = pgm_read_byte(&rgbChannels[Color]);
    setColor_RGB((channels & 0x01) ? 255 : 0,
                 (channels & 0x02) ? 255 : 0,
                 (channels & 0x04) ? 255 : 0);
  }
#endif
#ifdef PC_MENU
  static byte lastReportedColor = 255;
  if (PcLink::connected() && lastReportedColor != Color) {
    lastReportedColor = Color;
    pcPrintFlash(F("[LED]\t"));
    static const char ledLabels[] PROGMEM = "blue\0red\0purple\0green\0turquoise\0yellow\0white\0off";
    static const byte ledOffsets[] PROGMEM = { 0, 5, 9, 16, 22, 32, 39, 45 };
    if (Color < sizeof(ledOffsets))
      pcPrintlnFlash((const __FlashStringHelper*)(ledLabels + pgm_read_byte(&ledOffsets[Color])));
    else
      pcPrintlnFlash(F("unknown"));
  }
#endif
}

static void toggleLEDHardware() {
#if defined(ENABLE_VSELECT)
  // Nothing
#elif defined(HW5)
  // 3mm LED on D38, front of PCB
  PORTD ^= (1 << 7);
#elif defined(ENABLE_OLED)
  // 5mm LED on D10, above SD slot
  PORTB ^= (1 << 4);
#elif defined(ENABLE_LCD)  // HW4
  // UART0 TX belongs to PC storage; do not toggle D1 during transfers.
#elif defined(ENABLE_SERIAL)
  // 5mm LED on D10, above SD slot (HW3)
  PORTB ^= (1 << 4);  //HW4/HW5 LCD RST connects there now too
  // 3mm LED on D38, front of PCB (HW5)
  PORTB ^= (1 << 7);
#endif
}

// Local-only activity for raw transfers; do not notify the PC over UART0.
void blinkLEDLocal() {
  toggleLEDHardware();
}

void blinkLED() {
  toggleLEDHardware();
#ifdef PC_MENU
  PcLink::activityBlinking();
#endif
}

#if defined(HW5) && !defined(ENABLE_VSELECT)
// 3mm LED on D38, front of PCB
void statusLED(boolean on) {
  if (!on)
    PORTD |= (1 << 7);
  else
    PORTD &= ~(1 << 7);
}
#else
void statusLED(boolean on __attribute__((unused))) {
}
#endif

/******************************************
  Menu system
*****************************************/
unsigned char question_box(const __FlashStringHelper* question, char answers[7][20], uint8_t num_answers, uint8_t default_choice) {
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
  return questionBox_Display(question, answers, num_answers, default_choice);
#endif
#ifdef ENABLE_SERIAL
  return questionBox_Serial(question, answers, num_answers, default_choice);
#endif
}

#if defined(ENABLE_SERIAL) || defined(PC_MENU)
static void __attribute__((noinline,noclone)) printPcMenuOptions(
    const __FlashStringHelper* question, char answers[7][20], uint8_t num_answers) {
  pcPrintlnFlash(question);
  for (byte i = 0; i < num_answers; i++) {
    PcConsole.print(i);
    pcPrintFlash(F(")"));
    pcMenuRamLine(answers[i]);
  }
}
#endif
#if defined(ENABLE_SERIAL)
// PcConsole Monitor
byte questionBox_Serial(const __FlashStringHelper* question, char answers[7][20], uint8_t num_answers, uint8_t default_choice __attribute__((unused))) {
  // Print menu to serial monitor
  printPcMenuOptions(question, answers, num_answers);
  // Wait for user input
  pcPrintlnFlash(FS(FSTRING_EMPTY));
  pcPrintlnFlash(UI_TEXT("Please browse pages with 'u'(up) and 'd'(down)"));
  pcPrintlnFlash(UI_TEXT("and enter a selection by typing a number(0-6): _ "));
  pcPrintlnFlash(FS(FSTRING_EMPTY));
  // The PC entry box sends a line (for example "0\n"). Each menu consumes
  // one selection, so discard CR/LF left by the preceding menu.
  char incomingByte;
  do {
    while (!pcMenuInputReady()) {
    }
    incomingByte = readPcMenuByte();
  } while (incomingByte == '\r' || incomingByte == '\n');

  // Page up (u)
  if (incomingByte == 'u') {
    if (currPage > 1) {
      lastPage = currPage;
      currPage--;
    } else {
      root = 1;
    }
  }

  // Page down (d)
  else if (incomingByte == 'd') {
    if (numPages > currPage) {
      lastPage = currPage;
      currPage++;
    }
  }

  // Execute choice
  else if ((incomingByte >= '0') && (incomingByte < '7')) {
    numPages = 0;
  }

  // Print the received byte for validation e.g. in case of a different keyboard mapping
  //PcConsole.println(incomingByte);
  //PcConsole.println(FS(FSTRING_EMPTY));
  return incomingByte - '0';
}
#endif

// OLED & LCD
#if (defined(ENABLE_LCD) || defined(ENABLE_OLED))
// Display a question box with selectable answers. Make sure default choice is in (0, num_answers]
#ifdef PC_MENU
// Handle one PC-side menu command; physical controls remain in questionBox_Display.
static uint8_t handlePcMenuInputR82(char incomingByte, uint8_t num_answers,
                                    bool &bootHeaderSelected, uint8_t &pcButtonEvent)
    __attribute__((noinline));
static uint8_t handlePcMenuInputR82(char incomingByte, uint8_t num_answers,
                                    bool &bootHeaderSelected, uint8_t &pcButtonEvent) {
      if (incomingByte == 'H') {
        sd.copyPhysicalToPc(SS);
        PcLink::menuReady();
        return 1;
      }
      if (incomingByte == 'K') {
        unsigned long deadline = millis() + 3000UL;
        while (!pcMenuInputReady() && (long)(millis() - deadline) < 0) shortDelayMs(5);
        int action = readPcMenuByte();
        // New browser commands contain only Q plus newline. Drain old commands
        // without allocating a String or a path-sized stack array.
        bool ended=false, invalid=false;
        uint16_t drained=0;
        while((long)(millis()-deadline)<0 && drained<1024) {
          if(!pcMenuInputReady()) { shortDelayMs(1); continue; }
          int c=readPcMenuByte();
          if(c=='\n') { ended=true; break; }
          if(c!='\r') invalid=true;
          drained++;
        }
        if(action=='Q' && ended && !invalid) {
          if(!sd.browserRequest(SS)) pcPrintlnFlash(UI_TEXT("[SD Browser] request failed"));
        }
        else pcPrintlnFlash(UI_TEXT("[SD Browser] PC88 tool required or invalid command"));
        PcLink::menuReady();
    return 1;
      }
      if (incomingByte == 'I') {
        if (sd.selectPhysical(SS)) {
#ifdef ENABLE_GLOBAL_LOG
#if OPTION_SD_LOG_BULK && OPTION_SD_LOG_INCREMENTAL
          // Storage selection may change the physical file identity.
          sdLogScanCache.reset();
#endif
          if (loggingEnabled && !myLog) {
            if (myLog.open("/OSCR_LOG.txt", O_RDWR | O_CREAT | O_APPEND)) {
              myLog.print(F("OSCR ")); myLog.println(FS(FSTRING_VERSION));
              myLog.flush();
            } else {
              pcPrintlnFlash(UI_TEXT("[SD] Cannot open OSCR_LOG.txt"));
            }
          }
#endif
          pcPrintlnFlash(UI_TEXT("[Storage Mode] SD"));
        } else {
          pcPrintlnFlash(UI_TEXT("[Storage Mode] SD init failed; PC retained"));
        }
        PcLink::menuReady();
    return 1;
      }
      if (incomingByte == 'J') {
        sd.selectPc();
        pcPrintlnFlash(UI_TEXT("[Storage Mode] PC"));
        PcLink::menuReady();
    return 1;
      }
      // The GUI page buttons must change pages immediately.  Lower-case
      // u/d deliberately remain physical-button gestures for cursor motion.
      if ((incomingByte == '[' || incomingByte == ']') && numPages > 1) {
        const bool previous = incomingByte == '[';
        if (previous ? currPage > 1 : numPages > currPage) {
          lastPage = currPage;
          if (previous) --currPage;
          else ++currPage;
          return 2;
        }
        PcLink::menuReady();
        return 1;
      }
      // Persistent PC controls emulate the physical HW3 button even in an
      // ordinary numbered menu.  This preserves cursor movement within a
      // page; the existing physical-button code below also handles paging at
      // the first/last item.
      if (incomingByte == 'd') pcButtonEvent = 1;
      else if (incomingByte == 'u') pcButtonEvent = 2;
      else if (incomingByte == ' ') pcButtonEvent = 3;
      else if (incomingByte == 'l' || incomingByte == 'L') pcButtonEvent = 4;
      if (incomingByte >= '0' && incomingByte < ('0' + num_answers)) {
        bootHeaderSelected=false;
        choice = incomingByte - '0';
        pcPrintFlash(UI_TEXT("[Menu] accepted choice="));
        PcConsole.println(choice);
        numPages = 0;
    return 2;
      }
    
    return 0;
}
#endif

unsigned char questionBox_Display(const __FlashStringHelper* question, char answers[7][20], uint8_t num_answers, uint8_t default_choice) {
  const uint8_t displayedPage = currPage;
#ifdef PC_MENU
  // Mirror the same menu to the PC. Input remains active on both the HW3
  // button and the PC keyboard/clickable menu.
  printPcMenuOptions(question, answers, num_answers);
  if (numPages > 1) {
    pcPrintlnFlash(UI_TEXT("u) Previous page"));
    pcPrintlnFlash(UI_TEXT("d) Next page"));
  }
  pcPrintlnFlash(UI_TEXT("Select on reader or PC: _"));
#endif
redraw:
  //clear the screen
  display.clearDisplay();
  display.updateDisplay();
  display.setCursor(0, 8);
  display.setDrawColor(1);

  // change the rgb led to the start menu color
  rgbLed(default_choice);

  // print menu
  standaloneTitle(question);
  display.advanceDisplayRow();
  for (unsigned char i = 0; i < num_answers; i++) {
    // Add space for the selection dot
    display.print("   ");
    // Print menu item
    display.println(answers[i]);
    display.advanceDisplayRow();
  }
  display.updateDisplay();


  // start with the default choice
  choice = default_choice;

  // draw selection box
  display.drawBox(1, 8 * choice + 11, 3, 3);
  display.updateDisplay();

  unsigned long idleTime = millis();
  byte currentColor = 0;
  bool bootHeaderSelected = false;
  bool bootHeaderAvailable = standaloneHeaderSelectable(question);
#ifdef PC_MENU
  const auto reportCursor = [&]() {
    if (PcLink::connected()) {
      pcPrintFlash(UI_TEXT("[Control] menu-cursor "));
      PcConsole.println(bootHeaderSelected ? -1 : static_cast<int>(choice));
    }
  };
#endif
  uint8_t pcButtonEvent = 0;
  int8_t automaticChoice = standaloneMenu(question, answers, num_answers);
  if (automaticChoice == -2) return 0;
  if (automaticChoice >= 0) { choice = automaticChoice; numPages = 0; goto selected; }


  // wait until user makes his choice
#ifdef PC_MENU
  reportCursor();
  PcLink::menuReady();
#endif
  while (1) {
#ifdef PC_MENU
    // Poll PC input without disabling the physical controls. Ignore line
    // endings left by the PC entry box.
    if (pcMenuInputReady()) {
      const char incomingByte = readPcMenuByte();
      const uint8_t pcInputResult = handlePcMenuInputR82(
          incomingByte, num_answers, bootHeaderSelected, pcButtonEvent);
      if (pcInputResult == 1) continue;
      if (pcInputResult == 2) break;
    }
#endif
    // Standalone right/knob holds commit only after release. PC controls
    // retain their existing paths and never race the firmware automator.
    if (!bootHeaderSelected && !PcLink::connected() && !standaloneInputBlocked()) {
      uint8_t resolved = standaloneTarget(question, answers[choice], true);
      if (resolved && standaloneRightDown()) {
        bool changed = false;
        bool canAuto = standaloneTarget(question, answers[choice], false) != 0;
        bool selectedNow = standaloneHold(resolved, changed, canAuto);
        if (selectedNow) { numPages=0; goto selected; }
        // Redraw the same page after a preset toggle or cancelled preview.
        default_choice=choice; goto redraw;
      }
    }

    // Attract Mode
    if (millis() - idleTime > 300000) {
      if ((millis() - idleTime) % 4000 == 0) {
        if (currentColor < 5) {
          currentColor++;
          if (currentColor == 1) {
            currentColor = 2;  // skip red as that signifies an error to the user
          }
        } else {
          currentColor = 0;
        }
        rgbLed(currentColor);
      }
    }

    /* Check Button/rotary encoder
      1 click/clockwise rotation
      2 doubleClick/counter clockwise rotation
      3 hold/press
      4 longHold */
    uint8_t b;
#ifdef PC_MENU
    if (pcButtonEvent) {
      b = pcButtonEvent;
      pcButtonEvent = 0;
    } else
#endif
      b = checkButton();

    if (bootHeaderAvailable) {
      BootDumpCursorAction headerAction = bootDumpCursorAction(
          bootHeaderSelected, b, choice, num_answers, currPage<=1, currPage>=numPages);
      if (headerAction == BD_DISABLE) {
        standaloneDisablePreset();
        default_choice=0;
        goto redraw;
      }
      if (headerAction != BD_NORMAL) {
        display.setDrawColor(0);
        display.drawBox(1, bootHeaderSelected ? 3 : 8*choice+11, 3, 3);
        display.setDrawColor(1);
        if (headerAction == BD_PREVIOUS_PAGE) {
          lastPage=currPage; currPage--; break;
        }
        bootHeaderSelected = headerAction == BD_HEADER;
        if (headerAction == BD_FIRST) choice=0;
        if (headerAction == BD_LAST) choice=num_answers-1;
        display.drawBox(1, bootHeaderSelected ? 3 : 8*choice+11, 3, 3);
        display.updateDisplay();
        idleTime=millis();
#ifdef PC_MENU
        reportCursor();
        PcLink::menuReady();
#endif
        checkUpdater();
        continue;
      }
    }

    // Both directions erase the old cursor before changing pages or rows.
    if (b == 1 || b == 2) {
      idleTime = millis();
      display.setDrawColor(0);
      display.drawBox(1, 8 * choice + 11, 3, 3);
      display.setDrawColor(1);
      display.updateDisplay();

      if (b == 2) {
        if (choice > 0) {
          choice--;
        } else if (currPage > 1) {
          lastPage = currPage;
          currPage--;
          break;
        } else if (filebrowse == 1 && root != 1) {
          root = 1;
          break;
        } else {
          choice = num_answers - 1;
        }
      } else if (choice == num_answers - 1 && numPages > currPage) {
        lastPage = currPage;
        currPage++;
        break;
      } else {
        if (++choice >= num_answers) choice = 0;
      }

      display.drawBox(1, 8 * choice + 11, 3, 3);
      display.updateDisplay();
      rgbLed(choice);
    }

    // if the Cart Readers button is hold continiously leave the menu
    // so the currently highlighted action can be executed

    if (b == 3) {
      idleTime = millis();
      // All done
      numPages = 0;
      break;
    }

#ifdef PC_MENU
    // Cursor-only PC gestures do not redraw the menu, so explicitly release
    // the next input after the acknowledgement consumed this one.
    if (b == 1 || b == 2) reportCursor();
    if (b == 1 || b == 2 || b == 4) PcLink::menuReady();
#endif

    checkUpdater();
  }

selected:
  // pass on user choice
  rgbLed(black_color);
  if (currPage != displayedPage)
    return choice;  // The caller will render the next page without executing this row.

  pcPrintFlash(UI_TEXT("[Menu] returning choice="));
  PcConsole.println(choice);

#ifdef ENABLE_GLOBAL_LOG
  // Reserve the connected console reset event for the actual restart.
  if (!PcLink::connected() || strcmp_P(answers[choice], FSTRING_RESET) != 0) {
    printBlankLine();
    print_Msg(UI_TEXT("[+] "));
    println_Msg(answers[choice]);
  }
#endif

  return choice;
}
#endif

void checkUpdater() {
#if !defined(ENABLE_SERIAL) && defined(ENABLE_UPDATER)
  if (ClockedSerial.available() > 0) {
    String cmd = ClockedSerial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "VERCHK") {  // VERCHK: Gets OSCR version and features
      fixedDelayMs<500>();
      printVersionToSerial();
    } else if (cmd == "GETCLOCK") {  // GETCLOCK: Gets the MEGA's current clock speed.
#if defined(ENABLE_3V3FIX)
      ClockedSerial.print(F("Clock is running at "));
      ClockedSerial.print((clock == CS_16MHZ) ? 16UL : 8UL);
      ClockedSerial.println(F("MHz"));
#else                                               /* !ENABLE_3V3FIX */
      ClockedSerial.println(FS(FSTRING_MODULE_NOT_ENABLED));
#endif                                              /* ENABLE_3V3FIX */
    } else if (cmd.substring(1, 8) == "ETVOLTS") {  // (G/S)ETVOLTS: Get and set the voltage.
#if defined(ENABLE_VSELECT)
      if (cmd != "GETVOLTS") {
        switch (cmd.substring(9, 10).toInt()) {
          case 3: setVoltage(VOLTS_SET_3V3); break;
          case 5: setVoltage(VOLTS_SET_5V); break;
        }
      }
      ClockedSerial.print(F("Voltage is set to "));
      ClockedSerial.print((voltage == VOLTS_SET_5V) ? 5 : 3.3);
      ClockedSerial.println(F("V"));
#else  /* !ENABLE_VSELECT */
      ClockedSerial.println(FS(FSTRING_MODULE_NOT_ENABLED));
#endif /* ENABLE_VSELECT */
    }
    // RTC commands
    else if (cmd.substring(1, 7) == "ETTIME") {  // (G/S)ETTIME: Get and set the date/time.
#if defined(ENABLE_RTC)
      if (cmd != "GETTIME") {
        ClockedSerial.println(F("Setting Time..."));
        rtc.adjust(DateTime(cmd.substring(8).toInt()));
      }
      ClockedSerial.print(F("Current Time: "));
      char time[21];
      ClockedSerial.println(RTCStamp(time));
#else  /* !ENABLE_RTC */
      ClockedSerial.println(FS(FSTRING_MODULE_NOT_ENABLED));
#endif /* ENABLE_RTC */
    } else {
      ClockedSerial.print(FS(FSTRING_OSCR));
      ClockedSerial.println(F(": Unknown Command"));
    }
  }
#endif
}

/******************************************
  User Control
*****************************************/
// Using PcConsole Monitor
#if defined(SERIAL_MONITOR) && !defined(ENABLE_OLED) && !defined(ENABLE_LCD)
uint8_t checkButton() {
  while (!pcMenuInputReady()) {
  }
  // read() can't return -1 since there's data available.
  char incomingByte = readPcMenuByte();

  //Next
  if (incomingByte == 'd') {
    return 1;
  }

  //Previous
  else if (incomingByte == 'u') {
    return 2;
  }

  //Selection
  else if ((incomingByte == ' ') || (incomingByte == '0')) {
    return 3;
  }

  //Long Press (simulate)
  else if ((incomingByte == 'l') || (incomingByte == 'L')) {
    return 4;
  }

  return 0;
}

void wait_serial() {
  if (errorLvl) {
    errorLvl = 0;
  }
  while (!pcMenuInputReady()) {
  }
  // Result is ignored
  readPcMenuByte();
  pcPrintlnFlash(FS(FSTRING_EMPTY));
}
#endif

// Using one or two push buttons (HW1/HW2/HW3)
#if defined(ENABLE_OLED)
// Read button state
uint8_t checkButton() {
#ifdef PC_MENU
  if (pcMenuInputReady()) {
    // Numeric input belongs to questionBox_Display(). Peeking prevents this
    // physical-button fallback from swallowing a digit between menu polls.
    char incomingByte = PcConsole.peek();
    if (incomingByte == 'd') { readPcMenuByte(); return 1; }
    if (incomingByte == 'u') { readPcMenuByte(); return 2; }
    if (incomingByte == ' ') { readPcMenuByte(); return 3; }
    if (incomingByte == 'l' || incomingByte == 'L') { readPcMenuByte(); return 4; }
  }
#endif
#ifdef ENABLE_BUTTON2
  byte eventButton2 = checkButton2();
  if ((eventButton2 > 0) && (eventButton2 < 2))
    return 3;
  else if (eventButton2 > 2)
    return 4;
#endif
  return (checkButton1());
}

// Read button 1
uint8_t OledButtonState::check(boolean reading) {
  uint8_t event = 0;
  buttonVal = reading;
  // Button pressed down
  if (buttonVal == LOW && buttonLast == HIGH && (millis() - upTime) > debounce) {
    downTime = millis();
    ignoreUp = false;
    waitForUp = false;
    singleOK = true;
    holdEventPast = false;
    longholdEventPast = false;
    if ((millis() - upTime) < DCgap && DConUp == false && DCwaiting == true) DConUp = true;
    else DConUp = false;
    DCwaiting = false;
  }
  // Button released
  else if (buttonVal == HIGH && buttonLast == LOW && (millis() - downTime) > debounce) {
    if (!ignoreUp) {
      upTime = millis();
      if (DConUp == false) DCwaiting = true;
      else {
        event = 2;
        DConUp = false;
        DCwaiting = false;
        singleOK = false;
      }
    }
  }
  // Test for normal click event: DCgap expired
  if (buttonVal == HIGH && (millis() - upTime) >= DCgap && DCwaiting == true && DConUp == false && singleOK == true) {
    event = 1;
    DCwaiting = false;
  }
  // Test for hold
  if (buttonVal == LOW && (millis() - downTime) >= holdTime) {
    // Trigger "normal" hold
    if (!holdEventPast) {
      event = 3;
      waitForUp = true;
      ignoreUp = true;
      DConUp = false;
      DCwaiting = false;
      //downTime = millis();
      holdEventPast = true;
    }
    // Trigger "long" hold
    if ((millis() - downTime) >= longHoldTime) {
      if (!longholdEventPast) {
        event = 4;
        longholdEventPast = true;
      }
    }
  }
  buttonLast = buttonVal;
  return event;
}

uint8_t checkButton1() {
  return oledButton1.check(PIND & (1 << 7));
}

// Read button 2
uint8_t checkButton2() {
  if (standaloneInputBlocked()) return 0;
  return oledButton2.check(PING & (1 << 2));
}

// Wait for user to push button
void wait_btn() {
  // Change led to green
  if (errorLvl == 0)
    rgbLed(green_color);

#ifdef PC_MENU
  // Allow ordinary "Press Button..." waits to be dismissed from the PC.
  PcLink::pressButtonReady();
#endif
  while (1) {
#ifdef PC_MENU
    if (pcMenuInputReady()) {
      readPcMenuByte();
      errorLvl = 0;
      break;
    }
#endif
    // get input button
    uint8_t b = checkButton();

    // if the cart readers input button is pressed shortly
    if (b == 1) {
      errorLvl = 0;
      break;
    }

    // if the cart readers input button is pressed long
    if (b == 3) {
      if (errorLvl) {
        errorLvl = 0;
      }
      break;
    }

    checkUpdater();
  }
}
#endif

// Using rotary encoder (HW4/HW5)
#if (defined(ENABLE_LCD) && defined(ENABLE_ROTARY))
// Read encoder state
uint8_t checkButton() {
  // Read rotary encoder
  encoder.tick();
  int newPos = encoder.getPosition();
  // Read button
  boolean reading = standaloneInputBlocked() ? HIGH : ((PING & (1 << PING2)) >> PING2);

  // Check if rotary encoder has changed
  if (rotaryPos != newPos) {
    int8_t rotaryDir = static_cast<int8_t>(encoder.getDirection());
    rotaryPos = newPos;
    if (rotaryDir == 1) {
      return 1;
    } else if (rotaryDir == -1) {
      return 2;
    }
  } else if (reading != buttonState) {
    if (reading != lastButtonState) {
      lastDebounceTime = millis();
      lastButtonState = reading;
    } else if ((millis() - lastDebounceTime) > debounceDelay) {
      buttonState = reading;
      // Button was pressed down
      if (buttonState == 0) {
        rgbLed(black_color);
        unsigned long pushTime = millis();
        // Wait until button was let go again
        while ((PING & (1 << PING2)) >> PING2 == 0) {
          // Signal long press delay reached
          if ((millis() - pushTime) > 2000) {
            rgbLed(green_color);
          }
        }

        // 2 second long press
        if ((millis() - pushTime) > 2000) {
          return 4;
        }
        // normal press
        else {
          return 3;
        }
      }
    }
  }
  return 0;
}

// Wait for user to push button
void wait_btn() {
  // Change led to green
  if (errorLvl == 0)
    rgbLed(green_color);

  while (1) {
    // get input button
    uint8_t b = checkButton();

    // if the cart readers input button is pressed shortly
    if (b == 1) {
      errorLvl = 0;
      break;
    }

    // if the cart readers input button is pressed long
    if (b == 3) {
      if (errorLvl) {
        errorLvl = 0;
      }
      break;
    }

    checkUpdater();
  }
}

// Wait for user to rotate knob
void wait_encoder() {
  // Change led to green
  if (errorLvl == 0)
    rgbLed(green_color);

  while (1) {
    // Get rotary encoder
    encoder.tick();
    int newPos = encoder.getPosition();

    if (rotaryPos != newPos) {
      rotaryPos = newPos;
      errorLvl = 0;
      break;
    }
  }
}
#endif

/******************************************
  Filebrowser Module
*****************************************/
static uint32_t __attribute__((noinline,noclone)) browserNameId(const char* name, bool directory) {
  uint32_t id = 2166136261UL ^ directory;
  while (*name)
    id = (id ^ static_cast<uint8_t>(*name++)) * 16777619UL;
  return id;
}

static bool browserVisibleEntry() {
  return !myFile.isHidden() && (myFile.isDir() || myFile.isFile());
}

// The same ordinal is used in both sort orders. Keep the name identity
// separately so a changed directory cannot select a different visible row.
static bool browserOpenEntry(FsFile& dir, int16_t ordinal) {
  dir.rewind();
  while (myFile.openNext(&dir, O_READ)) {
    if (browserVisibleEntry() && ordinal-- == 0)
      return true;
    closeCurrentFile();
  }
  return false;
}

void fileBrowser(const __FlashStringHelper* browserTitle) {
  int16_t ordinals[7];
  uint32_t nameIds[7];
  char* name = reinterpret_cast<char*>(sdBuffer);
  int currFile;
  FsFile myDir;
  div_t page_layout;

  filebrowse = 1;

  // Root
  filePath[0] = '/';
  filePath[1] = '\0';

browserstart:
  // Set currFile back to 0
  currFile = 0;
  currPage = 1;
  lastPage = 1;

  // Open filepath directory
  if (!myDir.open(filePath)) {
    display_Clear();
    fatalSdError();
  }

  // Count files in directory
  while (myFile.openNext(&myDir, O_READ)) {
    if (browserVisibleEntry()) {
      currFile++;
    }
    closeCurrentFile();
  }
  myDir.close();

  page_layout = div(currFile, 7);
  numPages = page_layout.quot + (page_layout.rem ? 1 : 0);

  // Fill the array "answers" with 7 options to choose from in the file browser
  char answers[7][20];
  auto setRow = [&](byte row, int16_t ordinal, bool directory) {
    name[0] = '\0';
    myFile.getName(name, sizeof(sdBuffer));
    ordinals[row] = ordinal;
    nameIds[row] = browserNameId(name, directory);
    formatText_P(answers[row], FILEOPTS_LENGTH, directory ? PSTR("/%s") : PSTR("%s"), name);
  };

page:
#ifdef ENABLE_GLOBAL_LOG
  dont_log = true;
#endif
#ifndef SERIAL_MONITOR
  clearAndRefreshFlashLine(F("Sorting..."));
#endif
#ifdef ENABLE_GLOBAL_LOG
  dont_log = false;
#endif

  // If there are less than 7 entries, set count to that number so no empty options appear
  byte count = (currPage < numPages || page_layout.rem == 0) ? 7 : page_layout.rem;
  byte filled = 0;

  // Open filepath directory
  if (!myDir.open(filePath)) {
    display_Clear();
    fatalSdError();
  }

#if defined(OPTION_REVERSE_SORT)
  int16_t startIndex = currFile - ((currPage - 1) * 7) - 1;

  // Run twice: first for directories, then for files
  for (byte pass = 0; pass < 2; pass++) {
    for (int16_t index = startIndex; index >= 0 && filled < count; index--) {
      if (browserOpenEntry(myDir, index)) {
        bool isDir = myFile.isDir();
        if ((!pass && isDir) || (pass && !isDir))
          setRow(filled++, index, isDir);
        closeCurrentFile();
      }
    }
  }
#else
  int countFile = 0;
  // Run twice: first for directories, then for files
  for (byte pass = 0; pass < 2; pass++) {
    myDir.rewind();
    int16_t ordinal = 0;

    while (filled < count && myFile.openNext(&myDir, O_READ)) {
      if (browserVisibleEntry()) {
        bool isDir = myFile.isDir();
        if (((!pass && isDir) || (pass && !isDir)) &&
            countFile++ >= (currPage - 1) * 7)
          setRow(filled++, ordinal, isDir);
        ordinal++;
      }
      closeCurrentFile();
    }
  }
#endif
  myDir.close();

  if (filled == 0) {
    // Prevent SD error on empty folder
    count = 1;
    strcpy_P(answers[0], PSTR("Empty folder"));
  } else
    count = filled;

  // Create menu with title and 1-7 options to choose from
  unsigned char answer = question_box(browserTitle, answers, count, 0);

  // Check if the page has been switched
  if (currPage != lastPage) {
    lastPage = currPage;
    goto page;
  }

  // Setting root after question_box still allows to escape empty folder by scrolling left
  if (filled == 0) {
    root = 1;
  }

  // Check if we are supposed to go back to the root dir
  if (root) {
    // Change working dir to root
    filePath[0] = '/';
    filePath[1] = '\0';
    changeToStorageRoot();
    // Start again
    root = 0;
    goto browserstart;
  }

  if (answer >= filled || !myDir.open(filePath) || !browserOpenEntry(myDir, ordinals[answer])) {
    myDir.close();
    goto browserstart;
  }
  {
    name[0] = '\0';
    myFile.getName(name, sizeof(sdBuffer));
    const bool directory = myFile.isDir();
    closeCurrentFile();
    myDir.close();
    if (!name[0] || browserNameId(name, directory) != nameIds[answer])
      goto browserstart;

    const size_t parent = filePath[1] ? strlen(filePath) : 0;
    const size_t length = strlen(name);
    if (length >= sizeof(fileName) || parent + 1 + length >= sizeof(filePath)) {
      print_Error(UI_TEXT("File path too long"));
      goto page;
    }
    if (directory) {
      filePath[parent] = '/';
      memcpy(filePath + parent + 1, name, length + 1);
      goto browserstart;
    }
    memcpy(fileName, name, length + 1);
  }
  changeToStorageRoot();
  filebrowse = 0;
}

/******************************************
  Main loop
*****************************************/
typedef void (*CoreLoopHandler)();
static const CoreLoopHandler coreLoopHandlers[] PROGMEM = {
#ifdef ENABLE_N64
  n64CartMenu,
  n64ControllerMenu,
#endif
#ifdef ENABLE_SNES
  snesMenu,
#endif
#if (defined(ENABLE_SFM) && defined(ENABLE_SNES))
  sfmMenu,
#ifdef ENABLE_FLASH
  sfmFlashMenu,
#endif
  sfmGameOptions,
#endif
#ifdef ENABLE_GBX
  gbMenu,
  gbaMenu,
  gbmMenu,
#ifdef ENABLE_FLASH
  gbSmartMenu,
  gbSmartFlashMenu,
  gbSmartGameOptions,
#endif
#endif
#ifdef ENABLE_FLASH8
  flashromMenu8,
#ifdef ENABLE_FLASH16
  flashromMenu16,
  epromMenu,
#endif
#endif
#ifdef ENABLE_MD
  mdCartMenu,
  segaCDMenu,
#endif
#ifdef ENABLE_PCE
  pceMenu,
#endif
#if (defined(ENABLE_SV) && defined(ENABLE_SNES))
  svMenu,
#endif
#ifdef ENABLE_NES
  nesMenu,
#endif
#ifdef ENABLE_SMS
  smsMenu,
#endif
#ifdef ENABLE_WS
  wsMenu,
#endif
#ifdef ENABLE_NGP
  ngpMenu,
#endif
#ifdef ENABLE_INTV
  intvMenu,
#endif
#ifdef ENABLE_COLV
  colMenu,
#endif
#ifdef ENABLE_VBOY
  vboyMenu,
#endif
#ifdef ENABLE_WSV
  wsvMenu,
#endif
#ifdef ENABLE_PCW
  pcwMenu,
#endif
#ifdef ENABLE_ODY2
  ody2Menu,
#endif
#ifdef ENABLE_ARC
  arcMenu,
#endif
#ifdef ENABLE_FAIRCHILD
  fairchildMenu,
#endif
#ifdef ENABLE_SUPRACAN
  suprAcanMenu,
#endif
#ifdef ENABLE_MSX
  msxMenu,
#endif
#ifdef ENABLE_POKE
  pokeMenu,
#endif
#ifdef ENABLE_LOOPY
  loopyMenu,
#endif
#ifdef ENABLE_C64
  c64Menu,
#endif
#ifdef ENABLE_2600
  a2600Menu,
#endif
#ifdef ENABLE_5200
  a5200Menu,
#endif
#ifdef ENABLE_7800
  a7800Menu,
#endif
#ifdef ENABLE_JAGUAR
  jagMenu,
#endif
#ifdef ENABLE_LYNX
  lynxMenu,
#endif
#ifdef ENABLE_VECTREX
  vectrexMenu,
#endif
#if (defined(ENABLE_ST) && defined(ENABLE_SNES))
  stMenu,
#endif
#if (defined(ENABLE_GPC) && defined(ENABLE_SNES))
  gpcMenu,
#endif
#ifdef ENABLE_ATARI8
  atari8Menu,
#endif
#ifdef ENABLE_BALLY
  ballyMenu,
#endif
#ifdef ENABLE_LJ
  ljMenu,
#endif
#ifdef ENABLE_LJPRO
  ljproMenu,
#endif
#ifdef ENABLE_PV1000
  pv1000Menu,
#endif
#ifdef ENABLE_VIC20
  vic20Menu,
#endif
#ifdef ENABLE_LEAP
  leapMenu,
#endif
#ifdef ENABLE_RCA
  rcaMenu,
#endif
#ifdef ENABLE_TI99
  ti99Menu,
#endif
#ifdef ENABLE_PYUUTA
  pyuutaMenu,
#endif
#ifdef ENABLE_TRS80
  trs80Menu,
#endif
#ifdef ENABLE_VSMILE
  vsmileMenu,
#endif
#if (defined(ENABLE_CPS3) && defined(ENABLE_FLASH8) && defined(ENABLE_FLASH16))
  flashromCPS_Cartridge,
  flashromCPS_SIMM4x8,
  flashromCPS_SIMM2x8,
  nullptr,
  nullptr,
#endif
  resetArduino
};
static_assert((sizeof(coreLoopHandlers) / sizeof(coreLoopHandlers[0])) == (CORE_MAX + 1),
              "coreLoopHandlers must follow the CORES enum");

void loop() {
  const uint8_t currentMode = static_cast<uint8_t>(mode);
  if (currentMode <= CORE_MAX) {
    CoreLoopHandler handler;
    memcpy_P(&handler, &coreLoopHandlers[currentMode], sizeof(handler));
    if (handler) handler();
  }
  sd.finishDump();
}

//******************************************
// End of File
//******************************************

