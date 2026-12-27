#pragma once
// Local GCC choices measured in PC136 rounds 22, 30, 31 and 32. Keep other toolchains on their defaults.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && \
    (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3

unsigned char questionBox_Display(const __FlashStringHelper*,char [7][20],uint8_t,uint8_t) __attribute__((optimize("no-split-wide-types,no-move-loop-invariants")));
void fileBrowser(const __FlashStringHelper*) __attribute__((optimize("no-split-wide-types,no-gcse")));
uint32_t calculateCRC(char*,char*,unsigned long) __attribute__((optimize("no-split-wide-types,no-tree-dominator-opts")));

#if defined(ENABLE_N64)
void n64ControllerMenu() __attribute__((optimize("no-split-wide-types,no-gcse")));
#endif

#if defined(ENABLE_N64) && defined(ENABLE_FLASH)
static void writeReproWordsR6_N64(unsigned long,byte,byte) __attribute__((optimize("no-tree-reassoc")));
#endif

#if defined(ENABLE_GBX) && defined(ENABLE_FLASH)
static void writeReproBufferR8_GBA(unsigned long,byte,bool) __attribute__((optimize("no-ivopts")));
void read369in1(byte,byte) __attribute__((optimize("no-split-wide-types,no-ivopts")));
#endif

#if defined(ENABLE_MD) && defined(ENABLE_FLASH)
static void writeReproR9_MD(bool) __attribute__((optimize("no-tree-loop-optimize")));
#endif

#if defined(ENABLE_NES)
static void enterNesSystemMenuR51() __attribute__((optimize("no-split-wide-types")));
static void configureMapperP16_NES() __attribute__((optimize("no-gcse")));
#endif

#if defined(ENABLE_NES) && defined(ENABLE_FLASH)
static void programA29040DataR3_NES(uint32_t,uint32_t,void (*)(uint16_t,uint8_t),uint8_t (*)(uint16_t),char*) __attribute__((optimize("no-ivopts")));
#endif

#if defined(ENABLE_SNES)
void visitSramBanks_SNES(byte,long,long,long,void (*)(byte,long,long,byte),byte) __attribute__((optimize("no-move-loop-invariants")));
#endif

#if defined(ENABLE_MSX)
// The MSX-only image is 70 bytes smaller with the default. Limit this
// option to the measured combinations that also include SNES.
#if defined(ENABLE_SNES)
void readROM_MSX() __attribute__((optimize("no-split-wide-types")));
#endif
static void readMappedBanksR89_MSX(uint16_t,uint8_t,uint8_t,uint16_t) __attribute__((optimize("no-move-loop-invariants")));
#endif

// R30. Local choices measured with the R22 toolchain guard above.
void draw_progressbar(uint32_t,uint32_t,bool,bool) __attribute__((optimize("no-tree-dominator-opts,no-reorder-blocks")));

#ifdef ENABLE_GBX
void gbxMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-scev-cprop,no-gcse")));
#if defined(HW3) && !defined(ENABLE_FLASH)
void gbMenu() __attribute__((optimize("no-gcse")));
#else
void gbMenu() __attribute__((optimize("no-tree-scev-cprop")));
#endif
void gbmMenu() __attribute__((optimize("no-tree-loop-optimize")));
void getCartInfo_GB() __attribute__((optimize("no-tree-dominator-opts,no-reorder-blocks")));
#if defined(HW5) && !defined(ENABLE_FLASH)
void gbaMenu() __attribute__((optimize("no-tree-loop-optimize")));
#else
void gbaMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts")));
#endif
static void findGbaSaveInfoR83_GBA(char*,char*) __attribute__((optimize("no-move-loop-invariants,no-split-wide-types")));
#ifdef ENABLE_FLASH
bool gbxFlashCFI() __attribute__((optimize("no-tree-ter")));
void gbSmartGameMenu() __attribute__((optimize("no-tree-loop-optimize")));
void gbSmartFlashMenu() __attribute__((optimize("no-move-loop-invariants,no-gcse")));
void flashRepro_GBA(boolean) __attribute__((optimize("no-move-loop-invariants,no-reorder-blocks,no-split-wide-types")));
#endif
#endif

#ifdef ENABLE_N64
void n64CartMenu() __attribute__((optimize("no-tree-loop-optimize")));
#endif

#ifdef ENABLE_MD
void getCartInfo_MD() __attribute__((optimize("no-reorder-blocks")));
#endif

#ifdef ENABLE_SMS
void smsMenu() __attribute__((optimize("no-split-wide-types,no-gcse")));
#endif

#ifdef ENABLE_NGP
void ngpMenu() __attribute__((optimize("no-split-wide-types")));
static void enterNgpSystemMenuR51() __attribute__((optimize("no-tree-loop-optimize")));
#endif

#ifdef ENABLE_PCE
void pceMenu() __attribute__((optimize("no-gcse")));
#endif

#ifdef ENABLE_WS
static void enterWsSystemMenuR51() __attribute__((optimize("no-reorder-blocks,no-tree-loop-optimize")));
void wsMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-loop-optimize,no-gcse")));
#endif

#ifdef ENABLE_SNES
void readROM_SNES() __attribute__((optimize("no-tree-dominator-opts")));
void setup_Snes() __attribute__((optimize("no-split-wide-types-early,no-tree-dominator-opts")));
static void enterSnesSystemMenuR51() __attribute__((optimize("no-move-loop-invariants,no-gcse")));
void snesMenu() __attribute__((optimize("no-move-loop-invariants,no-tree-dominator-opts")));
#ifdef ENABLE_SFM
void sfmGameMenu() __attribute__((optimize("no-split-wide-types")));
#endif
#endif

// R32. File selection and selected console routines.
void wait() __attribute__((optimize("no-reorder-blocks")));
// Moving loop invariants saves Flash on these four database readers.
#if !defined(ENABLE_JAGUAR) && !defined(ENABLE_TI99) && !defined(ENABLE_VIC20) && !defined(ENABLE_WSV)
void seek_first_letter_in_database(FsFile&,byte) __attribute__((optimize("no-move-loop-invariants")));
#endif
#ifdef ENABLE_PCE
void read_rom_PCE(void) __attribute__((optimize("no-tree-loop-optimize")));
#endif
#ifdef ENABLE_MSX
void readDataLine_MSX(FsFile&,void*) __attribute__((optimize("no-tree-ter")));
void setRomName_MSX(const char*) __attribute__((optimize("no-split-wide-types")));
static byte selectDisplaySizeR85_MSX(bool) __attribute__((optimize("no-move-loop-invariants")));
#endif
#ifdef ENABLE_SNES
static void verifySramRange_SNES(byte,long,long,bool,byte) __attribute__((optimize("no-tree-coalesce-vars")));
#endif
#ifdef ENABLE_GBX
void readBlock_EEP(word,word) __attribute__((optimize("no-gcse")));
#endif
#ifdef ENABLE_N64
void n64Menu() __attribute__((optimize("no-tree-reassoc")));
void writeMPK() __attribute__((optimize("no-tree-loop-optimize")));
#endif

// R40. Without Wire's ISR, LTO places button handling and these setup
// routines between millis and the GBA retry receive loop. Group them away
// from the loop to retain all three short RCALLs. Do not change bus code.
#if defined(PC136_LOCAL_PRESETS) && defined(ENABLE_GBX) && defined(ENABLE_FLASH) && \
    defined(ENABLE_N64) && defined(ENABLE_PCE) && defined(ENABLE_FLASH8) && defined(ENABLE_FLASH16)
#define PC136_GROUP_SETUP
#define READER_SETUP __attribute__((section(".text.reader_setup")))
void startCFIMode(boolean) READER_SETUP;
void mapBlock369in1(uint32_t) READER_SETUP;
static void setMegaMemFlashProtection_GB(word) READER_SETUP;
static void identifyPelicanW29C020_GB() READER_SETUP;
void setROM_GBA() READER_SETUP;
static void setGamesharkFlashProtection_N64(unsigned long) READER_SETUP;
void resetFlash8() READER_SETUP;
void pin_read_write_PCE() READER_SETUP;
#undef READER_SETUP
#endif

#include "CompactLayout.h"
#endif
