// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Included inside the Mega2560/GCC 15.2 guard in CompactLoops.h. Require
// the usual 14 cores and three Flash modules. Controller tests are optional.
// The portable linker already uses --relax. Put frequently connected
// routines in the same input section so the linker can use RCALL/RJMP
// within +/-2048 words. Keep the normal long form whenever out of range.
// PC136_NEAR and PC136_LOW control placement only. No forced short calls.
#if defined(PC136_READER_BUS) && \
    defined(ENABLE_GBX) && defined(ENABLE_NGP) && defined(ENABLE_N64) && defined(ENABLE_NES) && \
    defined(ENABLE_MSX) && defined(ENABLE_PCE) && defined(ENABLE_SMS) && defined(ENABLE_MD) && \
    defined(ENABLE_SFM) && defined(ENABLE_SV) && defined(ENABLE_ST) && defined(ENABLE_SNES) && \
    defined(ENABLE_VBOY) && defined(ENABLE_WS) && defined(ENABLE_FLASH) && \
    defined(ENABLE_FLASH8) && defined(ENABLE_FLASH16)

// R42. The stock avr6 script puts .lowtext* after the program data and
// jump stubs. Prefer that space for switch tables and their targets so
// the 16-bit word addresses can point directly at code below 128 KiB.
// Keep both attributes local to declarations in this header.
#include "CompactState.h"
#include "CompactUi.h"
#define PC136_LOW(group) __attribute__((section(".lowtext.pc136." #group)))
#define PC136_NEAR(group) __attribute__((section(".text.pc136." #group)))

byte readBankR94_SFM_SV(byte, word) PC136_NEAR(sfm_sv);
void dataIn() PC136_NEAR(sfm_sv);
void controlOut_SNES() PC136_NEAR(sfm_sv);
void controlIn_SNES() PC136_NEAR(sfm_sv);
void controlOut_SFM() PC136_NEAR(sfm_sv);
void controlIn_SFM() PC136_NEAR(sfm_sv);
static void resetMappingPair_SFM() PC136_NEAR(sfm_sv);
void resetFlash_SFM(int) PC136_NEAR(sfm_sv);
void writeCheck_SV() PC136_NEAR(sfm_sv);
void idFlash_SFM(int) PC136_NEAR(sfm_sv);
static void selectSfmGameAndWait(byte) PC136_NEAR(sfm_sv);
void busyCheck_SFM(byte) PC136_NEAR(sfm_sv);
void display_Clear() PC136_NEAR(sfm_sv);
void resetFileBrowserToRoot() PC136_NEAR(sfm_sv);
void clearAndRootDirectory() PC136_NEAR(sfm_sv);
static void finishPackProgressP53_SV() PC136_NEAR(sfm_sv);
void eraseMapping(byte) PC136_NEAR(sfm_sv);
void sfmGameMenu() PC136_NEAR(sfm_sv);
void sfmFlashMenu() PC136_NEAR(sfm_sv);
void svMenu() PC136_NEAR(sfm_sv);
static void selectMappingPage_SFM(byte) PC136_NEAR(sfm_sv);
static void sendReproCommandR4_SFM(int, byte, bool) PC136_NEAR(sfm_sv);

void setAddress_N64(unsigned long) PC136_NEAR(n64);
word readWord_N64() PC136_NEAR(n64);
static bool matchesReproId_N64(const char*) PC136_NEAR(n64);
void writeWord_N64(word) PC136_NEAR(n64);
static void resetReproWordR5_N64(unsigned long, word) PC136_NEAR(n64);
static void eraseIntel4400Block_N64(unsigned long) PC136_NEAR(n64);
void resetIntel4400_N64() PC136_NEAR(n64);
void sendFlashromCommand_N64(unsigned long, byte) PC136_NEAR(n64);
static word probeReproIdR5_N64(unsigned long) PC136_NEAR(n64);
void sendFlashromGamesharkCommand_N64(uint16_t) PC136_NEAR(n64);
void evenXPaddrWrite(unsigned long, word) PC136_NEAR(n64);
static void writeReproWordsR6_N64(unsigned long, byte, byte) PC136_NEAR(n64);
void n64Menu() PC136_NEAR(n64);
void eraseSector_N64(unsigned long) PC136_NEAR(n64);
static void waitReproReady_N64(unsigned long) PC136_NEAR(n64);

static void writeByte_WSPort(uint8_t, uint8_t) PC136_NEAR(ws);
static uint8_t readByte_WSPort(uint8_t) PC136_NEAR(ws);
static void writeWord_WS(uint32_t, uint16_t) PC136_NEAR(ws);
static uint16_t readWord_WS(uint32_t) PC136_NEAR(ws);
static void pulseCLK_WS(uint8_t) PC136_NEAR(ws);
static void dataIn_WS() PC136_NEAR(ws);
static void driveAndUnlockFlash_WS() PC136_NEAR(ws);
static void outputEepromR62_WS() PC136_NEAR(ws);
static void finishRomLed_WS() PC136_NEAR(ws);
static void issueEepromRead_WS(uint16_t) PC136_NEAR(ws);
static void eraseWitchFlashSector_WS(uint32_t) PC136_NEAR(ws);
void wsMenu() PC136_NEAR(ws);
static void enterWsSystemMenuR51() PC136_NEAR(ws);
static bool openSelectedOrReportMissing() PC136_NEAR(ws);
static void fastProgramWitchFlash_WS(uint32_t, uint16_t) PC136_NEAR(ws);

static word romBankCount_GB() PC136_LOW(gbx);
byte readByte_GB(word) PC136_LOW(gbx);
static void writeGBRegister5555(uint8_t) PC136_LOW(gbx);
static void writeGBRegister7FE1(byte) PC136_LOW(gbx);
void send28LF040Potection_GB(bool) PC136_LOW(gbx);
void sendGamesharkCommand_GB(byte) PC136_LOW(gbx);
static void identifyGamesharkFlash_GB() PC136_LOW(gbx);
void showWritingFlashAndUpdate() PC136_LOW(gbx);
void showBlankCheckAndUpdate() PC136_LOW(gbx);
void startProgressBar(uint32_t) PC136_LOW(gbx);
static void requireOutputOrCreateError() PC136_LOW(gbx);
void browseRootFileAndClear() PC136_LOW(gbx);
void gbxMenu() PC136_LOW(gbx);
static void writeGBRegister2000(byte) PC136_LOW(gbx);
static void writeGBSramRegisterA000(uint8_t) PC136_LOW(gbx);
static uint8_t chooseFlashMenuOption(const __FlashStringHelper*, const uint8_t*, uint8_t) PC136_LOW(gbx);
bool gbxFlashCFI() PC136_LOW(gbx);

void writeFlash_MD(unsigned long, word) PC136_NEAR(md);
static void sendReproCommand_MD(byte) PC136_NEAR(md);
word readFlash_MD(unsigned long) PC136_NEAR(md);
void dataIn_MD() PC136_NEAR(md);
void enableSram_MD(boolean) PC136_NEAR(md);
void resetFlash_MD() PC136_NEAR(md);
void busyCheck_MD() PC136_NEAR(md);
void writeRealtec(unsigned long, byte) PC136_NEAR(md);
void writeFlashCFI_MD(byte, unsigned long, word) PC136_NEAR(md);
void sendCFICommand_MD(byte, byte) PC136_NEAR(md);
word readFlashCFI_MD(byte, unsigned long) PC136_NEAR(md);
void resetFlashCFIChip_MD(byte) PC136_NEAR(md);
bool identifyFlashCFIChip_MD(byte) PC136_NEAR(md);
static void transferCfiFileR6_MD(bool) PC136_NEAR(md);
static void writeReproR9_MD(bool) PC136_NEAR(md);
void mdMenu() PC136_NEAR(md);
void mdCartMenu() PC136_NEAR(md);

uint8_t readData_MSX(uint16_t) PC136_LOW(msx);
void writeData_MSX(uint16_t, uint8_t) PC136_LOW(msx);
static void writeMSXRegister4FFF(uint8_t) PC136_LOW(msx);
static void writeMSXRegister6000(uint8_t) PC136_LOW(msx);
static void writeMSXRegister7000(uint8_t) PC136_LOW(msx);
static void writeMSXRegisterA000(uint8_t) PC136_LOW(msx);
void enableCS() PC136_LOW(msx);
void disableCS() PC136_LOW(msx);
boolean testRAM(byte, byte) PC136_LOW(msx);
void checkRAM() PC136_LOW(msx);
static void readBlocks_MSX(uint8_t, uint8_t) PC136_LOW(msx);
static void readPairedRomR40_MSX(int) PC136_LOW(msx);
static void writeSramBlock_MSX(word) PC136_LOW(msx);
static void finishReadP28_MSX() PC136_LOW(msx);
void readROM_MSX() PC136_LOW(msx);
void msxMenu() PC136_LOW(msx);
static void readMappedBanksR89_MSX(uint16_t, uint8_t, uint8_t, uint16_t) PC136_LOW(msx);

static byte reproCfiKindR10(word, word, word) PC136_LOW(programmer);
void writeByte_Flash(unsigned long, byte) PC136_LOW(programmer);
byte readByte_Flash(unsigned long) PC136_LOW(programmer);
static void waitFlash28Ready(uint32_t) PC136_LOW(programmer);
void writeByteCommand_Flash(byte) PC136_LOW(programmer);
void writeByteCommandShift_Flash(byte) PC136_LOW(programmer);
int busyCheck29F032(uint32_t, byte) PC136_LOW(programmer);
void busyCheck29F1610() PC136_LOW(programmer);
void busyCheck29LV640(unsigned long, byte) PC136_LOW(programmer);
bool openFlashFile() PC136_LOW(programmer);
void setupCFI() PC136_LOW(programmer);
static void programFlash28(bool) PC136_LOW(programmer);
void writeFlash29F1610Common(boolean) PC136_LOW(programmer);
static void programFlash29(bool) PC136_LOW(programmer);
void flashromMenu8() PC136_LOW(programmer);

static void writeNESRegister8000(uint8_t) PC136_LOW(chr);
static void writeMmc3PairR59_NES(byte, byte) PC136_LOW(chr);
static void writeNESRegister6000(uint8_t) PC136_LOW(chr);
static void writePair68R61_NES(byte, byte) PC136_LOW(chr);
static void writeNESRegisterA000(uint8_t) PC136_LOW(chr);
static void dumpCHR8KiB() PC136_LOW(chr);
static void writeChrBankAndDump8_NES(unsigned int, uint8_t) PC136_LOW(chr);
static void dumpCHR1KiB() PC136_LOW(chr);
static void dumpCHR2KiB() PC136_LOW(chr);
static void dumpCHR4KiB() PC136_LOW(chr);
void readCHR(bool) PC136_LOW(chr);

void writeWord_GBA(unsigned long, word) PC136_NEAR(gba);
static void eraseIntelBlock_GBA(unsigned long) PC136_NEAR(gba);
static void programIntelBufferR4_GBA(unsigned long, const byte*, word, bool) PC136_NEAR(gba);
void resetIntel_GBA(unsigned long) PC136_NEAR(gba);
void reset369in1() PC136_NEAR(gba);
word readWord_GAB(unsigned long) PC136_NEAR(gba);
static void unlockRepro_GBA() PC136_NEAR(gba);
static void eraseIntelPrefix_GBA(unsigned long) PC136_NEAR(gba);
static void sectorEraseAMD_GBA(unsigned long) PC136_NEAR(gba);
static void writeReproBufferR8_GBA(unsigned long, byte, bool) PC136_NEAR(gba);
void flashRepro_GBA(boolean) PC136_NEAR(gba);
word readWord_GBA(unsigned long) PC136_NEAR(gba);

static bool mdIdHasPrefix(const char*, const char*) PC136_NEAR(md_info);
byte copyToRomName_MD(char*, const byte*, byte) PC136_NEAR(md_info);
word readWord_MD(unsigned long) PC136_NEAR(md_info);
static void readHeaderWords_MD(uint32_t, void*, uint8_t) PC136_NEAR(md_info);
static void showUnknownSramBase_MD(word) PC136_NEAR(md_info);
void getCartInfo_MD() PC136_NEAR(md_info);
void print_Msg_PaddedHex16(word) PC136_NEAR(md_info);
void printBlankLine() PC136_NEAR(md_info);
void showCartInfo_GB() PC136_NEAR(md_info);
void print_Msg_PaddedHexByte(byte) PC136_NEAR(md_info);

static bool validSaveCrcR70_NES(uint32_t) PC136_NEAR(nes);
void resetROM() PC136_NEAR(nes);
static void write_ram_byte(unsigned int, uint8_t) PC136_NEAR(nes);
static void setMapper80SramAccess_NES(byte) PC136_NEAR(nes);
static void printNesSaveCrcR73_NES(char*, uint32_t, const __FlashStringHelper*) PC136_NEAR(nes);
static void showA29040Title_NES() PC136_NEAR(nes);
void rgbLed(byte) PC136_NEAR(nes);
void A29040B_PRG_ResetFlash() PC136_NEAR(nes);
void closeAndGreenLed() PC136_NEAR(nes);
void nesMenu() PC136_NEAR(nes);

static uint8_t reverseHuCardBits_PCE(uint8_t) PC136_LOW(pce);
void pin_init_PCE() PC136_LOW(pce);
uint8_t read_byte_PCE(uint32_t) PC136_LOW(pce);
static bool matchesRomSignature_PCE(uint32_t, const char*, byte) PC136_LOW(pce);
void data_input_PCE() PC136_LOW(pce);
void flash_wait_status_PCE(uint8_t) PC136_LOW(pce);
void flash_mode_PCE() PC136_LOW(pce);
void write_byte_PCE(uint32_t, uint8_t) PC136_LOW(pce);
static void sendReproCommand_PCE(byte) PC136_LOW(pce);
static void beginProtectedTennokoeAccess_PCE() PC136_LOW(pce);
static void readProtectedTennokoeBlock_PCE(int, int) PC136_LOW(pce);
void read_rom_PCE() PC136_LOW(pce);
void pceMenu() PC136_LOW(pce);
void lock_tennokoe_bank_RAM() PC136_LOW(pce);

void writeByte_SMS(word, byte) PC136_NEAR(sms);
byte readByte_SMS(word) PC136_NEAR(sms);
static void readHeaderR103_SMS(char*, word, byte) PC136_NEAR(sms);
static void readBlock_SMS(word, uint8_t*) PC136_NEAR(sms);
void smsMenu() PC136_NEAR(sms);

word readWord_VB(unsigned long) PC136_NEAR(vboy);
byte readByte_VB(unsigned long) PC136_NEAR(vboy);
void getCartInfo_VB() PC136_NEAR(vboy);
void vboyMenu() PC136_NEAR(vboy);

static void setBusInput_SNES() PC136_NEAR(snes);
static void writeSnesRegister_SNES(word, byte) PC136_NEAR(snes);
static void writeCx4Mapping_SNES(byte) PC136_NEAR(snes);
static void restoreSpcPairR63_SNES() PC136_NEAR(snes);
byte readBank_SNES(byte, word) PC136_NEAR(snes);
static void prepareCx4Mapping_SNES() PC136_NEAR(snes);
static void readRomBanks_SNES(unsigned int, unsigned int, FsFile*, uint16_t) PC136_NEAR(snes);
void stMenu() PC136_NEAR(snes);
void readROM_SNES() PC136_NEAR(snes);
void snesMenu() PC136_NEAR(snes);

static void writeGBRegister4000(byte) PC136_NEAR(gb);
static void writeGBRegister0000(uint8_t) PC136_NEAR(gb);
static void writeGBRegister7555(byte) PC136_NEAR(gb);
static void writeGBRegisterA080(uint8_t) PC136_NEAR(gb);
static void enableMbc7Eeprom_GB() PC136_NEAR(gb);
static void waitMbc7EepromReady_GB() PC136_NEAR(gb);
static void sendMbc7Bit_GB() PC136_NEAR(gb);
void sendMBC7EEPROM_Inst_GB(uint8_t, uint8_t, uint16_t) PC136_NEAR(gb);
static void writeGBRegister4AAA(byte) PC136_NEAR(gb);
static void mbc6UnlockSequenceP16_GB() PC136_NEAR(gb);
static void transferSramBanks_GB(byte) PC136_NEAR(gb);
void gbMenu() PC136_NEAR(gb);

static void stopProgrammerTimer() PC136_LOW(flash16);
static void startProgrammerTimer() PC136_LOW(flash16);
void resetFlash16() PC136_LOW(flash16);
static void printProgrammerWords(bool, int) PC136_LOW(flash16);
static void selectProgrammerFile() PC136_LOW(flash16);
void flashromMenu16() PC136_LOW(flash16);
void epromMenu() PC136_LOW(flash16);

static void writeEepromLines_MD(byte) PC136_NEAR(md_eeprom);
void writeWord_CM(unsigned long, word) PC136_NEAR(md_eeprom);
static void setAcclaimLines_MD(byte, byte) PC136_NEAR(md_eeprom);
static void setEepromBit_MD(byte) PC136_NEAR(md_eeprom);
static void finishOrStopEeprom_MD(bool) PC136_NEAR(md_eeprom);
void EepromStart() PC136_NEAR(md_eeprom);

static void setChipSize128K(byte) PC136_LOW(snes_setup);
void setupSnesBusR49() PC136_LOW(snes_setup);
void setupSnesTailR49() PC136_LOW(snes_setup);
static void refreshMenuP17_PCE() PC136_LOW(snes_setup);
void id_Flash8() PC136_LOW(snes_setup);
void setup_Snes() PC136_LOW(snes_setup);
static void enterSnesSystemMenuR51() PC136_LOW(snes_setup);
void clearAndUpdateDisplay() PC136_LOW(snes_setup);

#if defined(ENABLE_CONTROLLERTEST)
void nextscreen() PC136_NEAR(n64_controller);
static bool n64Released(byte) PC136_NEAR(n64_controller);
static void drawN64Value(byte, int) PC136_NEAR(n64_controller);
static void drawN64Axis(byte, byte, char, int, bool) PC136_NEAR(n64_controller);
#endif
static void resetVerifyCount(unsigned long&) PC136_NEAR(n64_controller);
static void countVerifyMismatch(unsigned long&) PC136_NEAR(n64_controller);
void n64ControllerMenu() PC136_NEAR(n64_controller);

uint8_t readByte_NGP(uint32_t) PC136_NEAR(ngp);
static void writeReportLine(const __FlashStringHelper*) PC136_NEAR(ngp);
static void enterNgpSystemMenuR51() PC136_NEAR(ngp);
void ngpMenu() PC136_NEAR(ngp);

void writeByteCompensated_Flash(int, byte) PC136_LOW(cfi);
void sendCFICommand_Flash(byte) PC136_LOW(cfi);
void print_STR(byte, boolean) PC136_LOW(cfi);
void writeCFI_Flash(byte, byte, boolean) PC136_LOW(cfi);
void reproCFIMenu() PC136_LOW(cfi);

void gbSmartWriteFlashByte(uint32_t, uint8_t) PC136_NEAR(gbsmart);
void gbSmartResetFlash(uint8_t) PC136_NEAR(gbsmart);
void gbSmartWriteFlashFromMyFile(uint32_t) PC136_NEAR(gbsmart);
static void gbSmartEraseWindowR3(uint16_t) PC136_NEAR(gbsmart);
void gbSmartFlashMenu() PC136_NEAR(gbsmart);

byte readByte_GBM(word) PC136_LOW(gbm);
void promptAndWaitForButton() PC136_LOW(gbm);
void printCartInfo_N64() PC136_LOW(gbm);
void gbmMenu() PC136_LOW(gbm);
void send_GBM(byte) PC136_LOW(gbm);
void send_GBM(byte, word, byte) PC136_LOW(gbm);
void writeByte_GBM(word, byte) PC136_LOW(gbm);
static void prepareGbmWriteR5() PC136_LOW(gbm);
static void selectGbmWriteBankR5(byte) PC136_LOW(gbm);

static bool standaloneIs(const __FlashStringHelper*, const __FlashStringHelper*) PC136_NEAR(boot);
bool standaloneHeaderSelectable(const __FlashStringHelper*) PC136_NEAR(boot);
uint8_t standaloneTarget(const __FlashStringHelper*, const char*, bool) PC136_NEAR(boot);

void wait() PC136_LOW(wait);

void gbaMenu() PC136_NEAR(gba_menu);

// R48. Use the same layout and the same build guard for both message
// banks. Leave the pointer overloads in place for individual labels.
#define PC136_UI_PAGES
namespace PackedUi {
enum class First : uint8_t;
enum class Second : uint8_t;
struct PackedMessage;
static void println_Msg(const PackedMessage*) PC136_LOW(gbx);
static void print_Msg(const PackedMessage*) PC136_NEAR(md_info);
static void printLineAndRefresh(const PackedMessage*) PC136_NEAR(nes);
static void println_Msg(First) PC136_LOW(gbx);
static void print_Msg(First) PC136_NEAR(md_info);
static void printLineAndRefresh(First) PC136_NEAR(nes);
static void println_Msg(Second) PC136_LOW(gbx);
static void print_Msg(Second) PC136_NEAR(md_info);
static void printLineAndRefresh(Second) PC136_NEAR(nes);
}  // namespace PackedUi

// Place just these instantiations with their most frequent callers.
extern unsigned long cartSize, fileSize, sramSize, flashSize;
extern int romType;
extern word numBanks, flashid;
template PC136_NEAR(gba_menu) unsigned long loadState32<cartSize>();
template PC136_NEAR(n64) unsigned long loadState32<fileSize>();
template PC136_NEAR(ws) unsigned long loadState32<sramSize>();
template PC136_LOW(programmer) unsigned long loadState32<flashSize>();
template PC136_NEAR(md_info) void storeState32<cartSize>(unsigned long);
template PC136_LOW(cfi) void storeState32<flashSize>(unsigned long);
template PC136_NEAR(snes) word loadState16<word, numBanks>();
template PC136_LOW(gbx) word loadState16<word, flashid>();
template PC136_NEAR(snes) int loadState16<int, romType>();
template PC136_LOW(gbx) void fixedDelayMs<100>();

// R43. Function-specific options for the same 14-core three-Flash build.
// Keep the complete option list here when extending an older declaration.
// Keep the previous settings for all builds outside this guard.
static void configureMapperP16_NES() __attribute__((optimize("no-gcse,no-move-loop-invariants,no-guess-branch-probability,no-reorder-blocks")));

void gbSmartGetOneGame(struct GBSmartGameInfo*, byte, word) __attribute__((optimize("no-ivopts")));
unsigned long verifyFLASH_GBA(uint32_t, uint32_t) __attribute__((optimize("no-ivopts,no-tree-dominator-opts,no-tree-vrp")));

static void compareSram_N64(unsigned long, byte, bool) __attribute__((optimize("no-move-loop-invariants")));
void epromMenu() __attribute__((optimize("no-move-loop-invariants,no-gcse")));
void flashromMenu8() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts")));
void nesMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-vrp,no-split-wide-types,no-reorder-blocks")));
void readCHR(bool) __attribute__((optimize("no-move-loop-invariants,ira-algorithm=priority,no-tree-loop-optimize,no-tree-vrp,no-tree-ter,no-split-wide-types,no-gcse")));
void sfmFlashMenu() __attribute__((optimize("no-move-loop-invariants,ira-region=all,no-ssa-phiopt,no-tree-vrp")));
static void transferSramBanks_GB(byte) __attribute__((optimize("no-move-loop-invariants")));

void snesMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts,no-reorder-blocks,no-gcse,no-tree-vrp")));

void gbaMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts,no-tree-loop-optimize,no-forward-propagate,no-tree-reassoc,no-tree-vrp,no-ivopts,no-tree-ter")));

void wsMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-loop-optimize,no-gcse,no-tree-dominator-opts,no-reorder-blocks")));

void mdMenu() __attribute__((optimize("no-reorder-blocks,no-tree-vrp,no-tree-ter")));
void writeFlash_GB(byte, byte, boolean) __attribute__((optimize("no-reorder-blocks,no-tree-fre")));

void getCartInfo_MD() __attribute__((optimize("no-reorder-blocks,no-tree-loop-optimize,ira-algorithm=priority,no-tree-vrp")));

static void enterWsSystemMenuR51() __attribute__((optimize("no-reorder-blocks,no-tree-loop-optimize,no-gcse,no-late-combine-instructions")));

static void finishDbSaveLog(uint32_t) __attribute__((optimize("no-split-wide-types")));

void readROM_MSX() __attribute__((optimize("no-split-wide-types,no-gcse,ira-algorithm=priority,no-tree-vrp")));

void n64ControllerMenu() __attribute__((optimize("no-split-wide-types,no-gcse,no-tree-loop-optimize,no-tree-sink,no-move-loop-invariants,no-tree-vrp")));

void read369in1(byte, byte) __attribute__((optimize("no-split-wide-types,no-ivopts,no-move-loop-invariants,no-tree-loop-optimize,no-tree-vrp,no-reorder-blocks")));

boolean checkCartSelection(FsFile&, void (*)(FsFile&, void*), void*, void (*)(void*), void (*)(const char*)) __attribute__((optimize("no-split-wide-types-early")));

void write_SFM(int, uint32_t) __attribute__((optimize("no-tree-coalesce-vars,tree-tail-merge")));

void readROM_SNES() __attribute__((optimize("no-tree-dominator-opts,no-reorder-blocks,no-tree-forwprop")));

static void gbSmartVerifyWindowR3(uint16_t, uint32_t&) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp")));
void getCartInfo_GBA() __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-reorder-blocks")));
void getCartInfo_VB() __attribute__((optimize("no-tree-loop-optimize,no-expensive-optimizations,no-tree-vrp,no-reorder-blocks")));
void printFlash(int) __attribute__((optimize("no-tree-loop-optimize,no-tree-ter,no-split-wide-types")));
static void printProgrammerWords(bool, int) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void programGbmPageR9(word, byte, bool) __attribute__((optimize("no-tree-loop-optimize")));
static void programIntelBufferR4_GBA(unsigned long, const byte*, word, bool) __attribute__((optimize("no-tree-loop-optimize,no-split-wide-types,ira-region=all")));
static void readProgrammerWords(bool) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void readRomBanksR89_SFM(word, word, long) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void verifyFlashWordsR3_MD(unsigned long, byte, bool) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-reorder-blocks,no-ssa-phiopt")));
static void verifyProgrammerWords(bool) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void visitMmc1Sram_NES(word, bool) __attribute__((optimize("no-tree-loop-optimize,tree-tail-merge")));
void writeFlash16Common(boolean) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
void writeFlash29F1610Common(boolean) __attribute__((optimize("no-tree-loop-optimize")));
void writeSRAM(boolean) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-reorder-blocks")));

static void enterNgpSystemMenuR51() __attribute__((optimize("no-tree-loop-optimize,no-gcse,no-tree-tail-merge,ira-algorithm=priority")));

void read_rom_PCE() __attribute__((optimize("no-tree-loop-optimize,no-reorder-blocks,tree-tail-merge")));

void n64CartMenu() __attribute__((optimize("no-tree-loop-optimize,no-tree-reassoc,no-split-wide-types-early,no-ext-dce")));

static void writeReproWordsR6_N64(unsigned long, byte, byte) __attribute__((optimize("no-tree-reassoc,no-tree-loop-optimize,no-tree-ter,no-guess-branch-probability,no-reorder-blocks")));

void adjustFileSizeOffset(byte, byte, boolean) __attribute__((optimize("no-tree-sink,tree-tail-merge")));
static boolean compareChecksumValue_SNES(uint16_t, bool) __attribute__((optimize("no-tree-sink,no-tree-vrp,no-reorder-blocks")));

byte buildRomName(char*, const byte*, byte) __attribute__((optimize("no-tree-vrp,no-split-wide-types,ira-algorithm=priority")));
static void createRomFile_GBA() __attribute__((optimize("no-tree-vrp")));
void n64Menu() __attribute__((optimize("no-tree-vrp,no-gcse,no-move-loop-invariants,no-expensive-optimizations,no-ext-dce")));

// R44. Additional per-function options for the same 14-core profile.
// For functions declared in R43, extend the option list in place above.
static void executeFram_N64(byte) __attribute__((optimize("ira-algorithm=priority,no-move-loop-invariants")));
static void processSramReadR58_WS(uint32_t, uint32_t*) __attribute__((optimize("ira-algorithm=priority,no-move-loop-invariants,no-tree-reassoc,no-tree-ter")));

bool identifyFlashCFIChip_MD(byte) __attribute__((optimize("ira-algorithm=priority,no-split-wide-types")));

boolean compareCRCWithSource(const char*, uint32_t, boolean, int, boolean) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize,no-guess-branch-probability")));
static void dumpAccessoryRange_GB(word&, word, uint32_t&, uint32_t) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void dumpPulseChrR65_NES(word, word, word, byte, byte) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize,no-move-loop-invariants,no-tree-vrp")));
void readROM_MD(struct SdRomFastStream&) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize,no-tree-sra,no-split-wide-types")));
void writeMMC5RAM(word, word) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void writeReproPage_SFM(word, unsigned long) __attribute__((optimize("ira-algorithm=priority,no-tree-loop-optimize")));

void createDbSaveFolder(const char*, const char*) __attribute__((optimize("no-gcse,no-tree-vrp,no-reorder-blocks")));
void readROM_GB(struct SdRomFastStream&) __attribute__((optimize("no-gcse,no-ivopts,no-split-wide-types")));

void flashMenu() __attribute__((optimize("no-gcse,no-move-loop-invariants")));
static void processSramBlock_GB(word, bool) __attribute__((optimize("no-gcse,no-move-loop-invariants")));
void setup_MSX() __attribute__((optimize("no-gcse,no-move-loop-invariants")));

void readBlock_EEP(word, word) __attribute__((optimize("no-gcse,no-tree-loop-optimize,no-move-loop-invariants,no-split-wide-types")));

void pceMenu() __attribute__((optimize("no-gcse,no-tree-sink,tree-tail-merge")));

void verifyFlash(byte, byte, boolean) __attribute__((optimize("no-ivopts")));

static void writeReproBufferR8_GBA(unsigned long, byte, bool) __attribute__((optimize("no-ivopts,no-tree-reassoc,no-ext-dce")));

static void dumpAddrZeroPrg_NES(word, word, word, byte, word, word, byte) __attribute__((optimize("no-late-combine-instructions,ira-region=all")));
void get_line(char*, FsFile*, uint8_t) __attribute__((optimize("no-late-combine-instructions")));
void idFlash_SFM(int) __attribute__((optimize("no-late-combine-instructions")));

static byte selectDisplaySizeR85_MSX(bool) __attribute__((optimize("no-move-loop-invariants,no-tree-forwprop,no-tree-vrp,no-tree-ter")));

static void dispatchPrg_NES(uint8_t, int) __attribute__((optimize("no-move-loop-invariants,no-tree-loop-im,ira-algorithm=priority,no-tree-ter")));

void gbxMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-scev-cprop,no-gcse,ira-algorithm=priority,no-tree-loop-optimize")));

static void transferCfiFileR6_MD(bool) __attribute__((optimize("no-split-wide-types")));

unsigned char questionBox_Display(const __FlashStringHelper*, char [7][20], uint8_t, uint8_t) __attribute__((optimize("no-split-wide-types,no-move-loop-invariants,no-tree-pre,no-expensive-optimizations,no-gcse")));

uint32_t calculateCRC(char*, char*, unsigned long) __attribute__((optimize("no-split-wide-types,no-tree-dominator-opts,no-tree-loop-optimize,no-expensive-optimizations,no-gcse,no-ssa-phiopt,no-tree-vrp")));

void ngpMenu() __attribute__((optimize("no-split-wide-types,no-tree-vrp")));
void setRomName_MSX(const char*) __attribute__((optimize("no-split-wide-types,no-tree-vrp,no-tree-switch-conversion,no-bit-tests")));

void setup_Snes() __attribute__((optimize("no-split-wide-types-early,no-tree-dominator-opts,no-split-wide-types,tree-tail-merge")));

static void writeSramRange_SNES(byte, long, long, bool, byte) __attribute__((optimize("no-tree-coalesce-vars")));

void vboyMenu() __attribute__((optimize("no-tree-dce,no-tree-dominator-opts,no-tree-vrp")));

void draw_progressbar(uint32_t, uint32_t, bool, bool) __attribute__((optimize("no-tree-dominator-opts,no-reorder-blocks,no-split-wide-types,no-tree-fre,no-tree-pre,no-ssa-phiopt,no-tree-vrp")));

void getCartInfo_GB() __attribute__((optimize("no-tree-dominator-opts,no-reorder-blocks,no-tree-vrp")));

static uint16_t ramDisplaySizeR70_NES(int) __attribute__((optimize("no-tree-fre")));

static bool matchesNesHeaderCrc(const uint32_t*, uint8_t) __attribute__((optimize("no-tree-loop-im,no-tree-ter,no-split-wide-types")));
static void verifyAccessoryBanksR102_GB(bool) __attribute__((optimize("no-tree-loop-im")));

static void blankCheckRange_GB(word, word) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void verifyFlashRange_GB(word&, word) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));
static void writeBankR58_NES(size_t, size_t, size_t, void (*)(unsigned int, uint8_t)) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-tree-ter")));

void gbSmartGameMenu() __attribute__((optimize("no-tree-loop-optimize,ira-algorithm=priority,no-move-loop-invariants,no-expensive-optimizations,no-guess-branch-probability,no-reorder-blocks")));

static bool trySimpleNesRomBanks(bool, uint16_t, int16_t, uint16_t) __attribute__((optimize("no-tree-sra,no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));

byte blankcheck_SFM(int) __attribute__((optimize("no-tree-tail-merge,ira-algorithm=priority,no-gcse")));
static bool matchesDatabaseCrcR71_NES(uint32_t) __attribute__((optimize("no-tree-tail-merge,ira-algorithm=priority,no-gcse")));
boolean readEepromPageList(byte*, byte, byte) __attribute__((optimize("no-tree-tail-merge,ira-algorithm=priority,no-gcse")));
static void standaloneSetPreset(uint8_t) __attribute__((optimize("no-tree-tail-merge,ira-algorithm=priority,no-gcse")));

static void programReproBanksR7_GB(byte, byte) __attribute__((optimize("no-tree-ter,no-ssa-phiopt,no-tree-vrp")));

bool gbxFlashCFI() __attribute__((optimize("no-tree-ter,ira-algorithm=priority,no-split-wide-types")));

void createFolderAndOpenFile(const char*, const char*, const char*, const char*) __attribute__((optimize("no-tree-vrp")));
void printSdBuffer(word, word) __attribute__((optimize("no-tree-vrp,no-auto-inc-dec")));
static void visitMmc6Sram_NES(word, bool) __attribute__((optimize("no-tree-vrp,no-tree-ter,no-tree-loop-optimize")));

// R45. Keep the three-Flash guard for the additional options below.
void write_mmc1_byte(unsigned int, uint8_t) __attribute__((optimize("no-tree-loop-optimize")));
void sdHostBegin(uint8_t) __attribute__((optimize("no-inline-functions-called-once")));
void println_Msg(String) __attribute__((optimize("no-inline-functions-called-once")));
void println_Msg(byte, int) __attribute__((optimize("no-inline-functions-called-once")));
void println_Msg(const char*) __attribute__((optimize("no-inline-functions-called-once")));
void println_Msg(const __FlashStringHelper*) __attribute__((optimize("no-inline-functions-called-once")));
void println_Msg(unsigned long) __attribute__((optimize("no-inline-functions-called-once")));
void setRomnameFromString(const char*) __attribute__((optimize("no-tree-loop-optimize")));
void sdHostFinish() __attribute__((optimize("no-gcse")));
void gbSmartGameOptions() __attribute__((optimize("no-inline-functions-called-once")));
void idFlash16() __attribute__((optimize("no-tree-ter")));
static void md2mRoundStarted(uint8_t) __attribute__((optimize("no-caller-saves")));
void sdHostWriteDone(uint32_t, size_t, size_t) __attribute__((optimize("no-tree-ter")));

// The following settings were measured together with the placement changes.
// Existing R43 and R44 declarations retain their earlier options.
static void seekIndexedTextP55(FsFile&, bool, const char*, const char*, bool*, bool) __attribute__((optimize("ira-algorithm=priority,no-tree-ter,no-ssa-phiopt,no-tree-vrp")));

static bool applyReproCfiModeR10(byte, byte) __attribute__((optimize("no-cse-follow-jumps")));

void svMenu() __attribute__((optimize("no-expensive-optimizations,no-ssa-phiopt,no-tree-ter")));

void printMapperSelection_MSX(int) __attribute__((optimize("no-guess-branch-probability,no-tree-loop-optimize")));
void sfmMenu() __attribute__((optimize("no-guess-branch-probability,no-tree-loop-optimize")));

void gbSmartFlashMenu() __attribute__((optimize("no-move-loop-invariants,no-gcse,no-tree-vrp,no-tree-ter")));

static void enterSnesSystemMenuR51() __attribute__((optimize("no-move-loop-invariants,no-gcse,tree-tail-merge")));

void flashRepro_GBA(boolean) __attribute__((optimize("no-move-loop-invariants,no-reorder-blocks,no-split-wide-types,no-tree-loop-ivcanon")));

static void findGbaSaveInfoR83_GBA(char*, char*) __attribute__((optimize("no-move-loop-invariants,no-split-wide-types,no-tree-vrp,no-tree-ter")));

void seek_first_letter_in_database(FsFile&, byte) __attribute__((optimize("no-move-loop-invariants,no-tree-vrp,no-tree-ter")));

static word addrCRC(word) __attribute__((optimize("no-split-wide-types,ira-algorithm=priority")));
void createFolder(const char*, const char*, const char*, const char*) __attribute__((optimize("no-split-wide-types,ira-algorithm=priority")));
void dumpMMC5RAM(word, word) __attribute__((optimize("no-split-wide-types,ira-algorithm=priority")));
static void readHeaderR103_SMS(char*, word, byte) __attribute__((optimize("no-split-wide-types,ira-algorithm=priority")));

static void programFlash29(bool) __attribute__((optimize("no-split-wide-types,no-gcse")));

void smsMenu() __attribute__((optimize("no-split-wide-types,no-gcse,no-tree-loop-optimize,ira-algorithm=priority,no-ssa-phiopt")));

void fileBrowser(const __FlashStringHelper*) __attribute__((optimize("no-split-wide-types,no-gcse,no-tree-vrp,no-tree-ter")));

static void enterNesSystemMenuR51() __attribute__((optimize("no-split-wide-types,no-tree-loop-optimize,no-tree-vrp")));

void sfmGameMenu() __attribute__((optimize("no-split-wide-types,no-tree-ter,no-move-loop-invariants,no-ssa-phiopt,no-tree-vrp")));

void flashromMenu16() __attribute__((optimize("no-thread-jumps")));
static void printNESSettings() __attribute__((optimize("no-thread-jumps")));

static void verifySramRange_SNES(byte, long, long, bool, byte) __attribute__((optimize("no-tree-coalesce-vars,no-tree-loop-optimize,no-tree-vrp")));

void writeFLASH_GBA(boolean, uint32_t, uint32_t, boolean) __attribute__((optimize("no-tree-dominator-opts,no-tree-vrp")));

static void createChipFile_NES(const char*) __attribute__((optimize("no-tree-forwprop")));

void checkAltConf(char [9]) __attribute__((optimize("no-tree-fre,no-tree-pre,no-ssa-phiopt,no-tree-vrp")));
void mdCartMenu() __attribute__((optimize("no-tree-fre,no-tree-pre,no-ssa-phiopt,no-gcse")));
static void programFlash28(bool) __attribute__((optimize("no-tree-fre,no-tree-pre,no-tree-loop-optimize,no-ivopts,no-tree-ter")));

static void finishMd2mBlock() __attribute__((optimize("no-tree-loop-optimize,ira-algorithm=priority")));
void setupCFI() __attribute__((optimize("no-tree-loop-optimize,ira-algorithm=priority")));
void standaloneFileClosed(uint32_t) __attribute__((optimize("no-tree-loop-optimize,ira-algorithm=priority")));

void segaCDMenu() __attribute__((optimize("no-tree-loop-optimize,no-move-loop-invariants")));
static void verifyAccessoryRange_N64(unsigned long, unsigned long) __attribute__((optimize("no-tree-loop-optimize,no-move-loop-invariants,no-ssa-phiopt,no-tree-vrp")));

static void clearN64Rows(byte, byte) __attribute__((optimize("no-tree-loop-optimize,no-tree-coalesce-vars")));

void aboutScreen() __attribute__((optimize("no-tree-loop-optimize,no-tree-dce")));
bool standaloneHeaderSelectable(const __FlashStringHelper*) __attribute__((optimize("no-tree-loop-optimize,no-tree-dce")));

static void applyMmc6RamSize_NES() __attribute__((optimize("no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));
void changeSize_NGP() __attribute__((optimize("no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));
static bool openReproWrite_MD() __attribute__((optimize("no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));
static bool openSelectedOrReportMissing() __attribute__((optimize("no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));
static void writeSramBlock_MSX(word) __attribute__((optimize("no-tree-loop-optimize,no-tree-dominator-opts,no-tree-vrp")));

void gbSmartWriteFlashFromMyFile(uint32_t) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp")));
void setDbSaveTitle(const char*) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp")));
uint8_t standaloneTarget(const __FlashStringHelper*, const char*, bool) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp")));
static void visitMmc5Sram_NES(word, void (*visit)(word, word)) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp")));

static void writeReproR9_MD(bool) __attribute__((optimize("no-tree-loop-optimize,no-tree-vrp,no-reorder-blocks,no-ext-dce")));

unsigned long unscramble(unsigned long) __attribute__((optimize("no-tree-reassoc,no-tree-ter")));

unsigned int calc_checksum_GB(char*) __attribute__((optimize("no-tree-reassoc,no-tree-vrp")));
void msxMenu() __attribute__((optimize("no-tree-reassoc,no-tree-vrp")));

void printWrappedDisplayText(const char*) __attribute__((optimize("no-tree-scev-cprop,no-ivopts")));
static void readSnesDbField(char*, byte) __attribute__((optimize("no-tree-scev-cprop,no-ivopts")));

void gbMenu() __attribute__((optimize("no-tree-scev-cprop,no-tree-reassoc,no-tree-vrp")));

static uint32_t parseBoundedHexP53(const char*) __attribute__((optimize("no-tree-sink")));
void stMenu() __attribute__((optimize("no-tree-sink,no-ssa-phiopt,no-tree-vrp")));

boolean blankcheckFLASH_GBA(uint32_t) __attribute__((optimize("no-tree-ter,no-gcse")));
static bool identifyCommonFlash(bool) __attribute__((optimize("no-tree-ter,no-gcse")));
void readFLASH_GBA(boolean, uint32_t, uint32_t, bool) __attribute__((optimize("no-tree-ter,no-gcse")));
void rgbLed(byte) __attribute__((optimize("no-tree-ter,no-gcse")));

static uint8_t dataCRC(uint8_t*) __attribute__((optimize("no-tree-ter,no-move-loop-invariants")));
bool isPin_2t9_14t17_22t37_42t49_54t69(byte) __attribute__((optimize("no-tree-ter,no-move-loop-invariants,no-ssa-phiopt")));
static byte readSnesDbDecimalP41(byte) __attribute__((optimize("no-tree-ter,no-move-loop-invariants")));
void readSram(unsigned long, byte) __attribute__((optimize("no-tree-ter,no-move-loop-invariants")));

static void eraseIntelBlock_GBA(unsigned long) __attribute__((optimize("no-tree-ter,no-split-wide-types")));
static void sectorEraseAMD_GBA(unsigned long) __attribute__((optimize("no-tree-ter,no-split-wide-types")));

boolean testRAM(byte, byte) __attribute__((optimize("no-tree-ter,no-tree-loop-optimize")));

void readDataLine_MSX(FsFile&, void*) __attribute__((optimize("no-tree-ter,no-tree-loop-optimize,ira-algorithm=priority")));

static bool gbSmartBlankWindowR3(uint16_t) __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
static void modify369in1R7(byte, byte*) __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
int navigateMenu(int, int, void (*)(int)) __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
void printCartInfo_N64() __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
void printDataLine_NES(void*) __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
void showCartInfo_GB() __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));
static void writeSst28BlockR83_GB(word, word, bool) __attribute__((optimize("no-tree-vrp,no-reorder-blocks")));

static void finishNesRomMenuRead() __attribute__((optimize("no-tree-vrp,no-tree-ter,no-ssa-phiopt")));
static uint8_t handlePcMenuInputR82(char, uint8_t, bool&, uint8_t&) __attribute__((optimize("no-tree-vrp,no-tree-ter,no-ssa-phiopt,no-tree-loop-optimize")));
static void readDirectMenuDigitsR128(char*, uint8_t) __attribute__((optimize("no-tree-vrp,no-tree-ter")));
byte starting_letter(const char*) __attribute__((optimize("no-tree-vrp,no-tree-ter")));

// Shared AVR prologues return through a 16-bit word address. Placing these
// routines below 128 KiB avoids jump stubs for their return labels.
void aboutScreen() PC136_LOW(frames);
static void blankCheckRange_GB(word, word) PC136_LOW(frames);
boolean checkCartSelection(FsFile&, void (*)(FsFile&, void*), void*, void (*)(void*), void (*)(const char*)) PC136_LOW(frames);
static void compareSram_N64(unsigned long, byte, bool) PC136_LOW(frames);
static void dumpAccessoryRange_GB(word&, word, uint32_t&, uint32_t) PC136_LOW(frames);
static void enterNesSystemMenuR51() PC136_LOW(frames);
void fillSramRange_SNES(byte, long, long, byte) PC136_LOW(frames);
void gbSmartGameOptions() PC136_LOW(frames);
static void gbSmartVerifyWindowR3(uint16_t, uint32_t&) PC136_LOW(frames);
static bool openReproWrite_MD() PC136_LOW(frames);
void pcsMenu() PC136_LOW(frames);
static void printFlashTypeAndWait(const __FlashStringHelper*) PC136_LOW(frames);
void readDataLine_NES(FsFile&, void*) PC136_LOW(frames);
static void readOrVerifySram_SV(bool) PC136_LOW(frames);
void readPRG(bool) PC136_LOW(frames);
static void readProgrammerWords(bool) PC136_LOW(frames);
void readSramFileRange_SNES(byte, long, long, byte) PC136_LOW(frames);
static void restoreSdLogPositionP49(uint32_t, const __FlashStringHelper*) PC136_LOW(frames);
byte selectBlockNumber(boolean) PC136_LOW(frames);
static byte selectDisplaySizeR85_MSX(bool) PC136_LOW(frames);
void sfmMenu() PC136_LOW(frames);
static void showAccessoryEraseWarningP18_N64(const __FlashStringHelper*) PC136_LOW(frames);
static void verifyAccessoryBanksR102_GB(bool) PC136_LOW(frames);
unsigned long verifyFLASH_GBA(uint32_t, uint32_t) PC136_LOW(frames);
static void verifyFlashRange_GB(word&, word) PC136_LOW(frames);
static void verifyFlashWordsR3_MD(unsigned long, byte, bool) PC136_LOW(frames);
static void verifyProgrammerWords(bool) PC136_LOW(frames);
void verifySramFileRange_SNES(byte, long, long, byte) PC136_LOW(frames);
void verifySramFillRange_SNES(byte, long, long, byte) PC136_LOW(frames);
static void visitMmc1Sram_NES(word, bool) PC136_LOW(frames);
void write369in1(byte) PC136_LOW(frames);
void writeMMC5RAM(word, word) PC136_LOW(frames);
void writeMPK() PC136_LOW(frames);
static void writeReproPage_GB(word, byte) PC136_LOW(frames);
static void writeReproRangeR4_GB(word&, word, byte, uint32_t&, uint32_t) PC136_LOW(frames);
void writeSramFileRange_SNES(byte, long, long, byte) PC136_LOW(frames);

// Group frequent calls within range of the portable linker's relaxation.
void writeMapping_SFM(byte, uint32_t) PC136_NEAR(sfm_sv);
void verifyFlash(byte, byte, boolean) PC136_LOW(cfi);
static void writeSst28BlockR83_GB(word, word, bool) PC136_LOW(gbx);
static void identifyPelicanSstFlash_GB() PC136_LOW(gbx);
void oddXPaddrWrite(unsigned long, word) PC136_NEAR(n64);
bool openSelectedFileForRead() PC136_NEAR(n64);

// R46. Local AVR options for the three-Flash build.
static void readProgrammerId(byte) __attribute__((optimize("no-ext-dce")));

static byte reproCfiKindR10(word, word, word) __attribute__((optimize("no-ssa-phiopt,no-tree-vrp")));
static word selectReproMbc1BankR4_GB(word) __attribute__((optimize("no-ssa-phiopt,no-tree-vrp")));
static bool usesLv640Writer() __attribute__((optimize("no-ssa-phiopt,no-tree-vrp")));

void readDataLine_NES(FsFile&, void*) __attribute__((optimize("no-tree-loop-optimize,no-guess-branch-probability,no-reorder-blocks")));

#undef PC136_LOW
#undef PC136_NEAR
#endif
