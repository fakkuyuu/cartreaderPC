#pragma once
// Local GCC choices measured in tests/pc136-size-22. Keep other toolchains on their defaults.
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__) && \
    __GNUC__ == 15 && __GNUC_MINOR__ == 2 && !defined(PC136_DISABLE_AUTO_OPTIMIZE) && \
    (defined(HW3) || defined(HW5)) && defined(PC_MENU) && defined(PC_DUAL_STORAGE) && \
    defined(SPI_DRIVER_SELECT) && SPI_DRIVER_SELECT == 3

unsigned char questionBox_Display(const __FlashStringHelper*,char [7][20],uint8_t,uint8_t) __attribute__((optimize("no-split-wide-types")));
void fileBrowser(const __FlashStringHelper*) __attribute__((optimize("no-split-wide-types")));
uint32_t calculateCRC(char*,char*,unsigned long) __attribute__((optimize("no-split-wide-types")));

#if defined(ENABLE_N64)
void n64ControllerMenu() __attribute__((optimize("no-split-wide-types")));
#endif

#if defined(ENABLE_N64) && defined(ENABLE_FLASH)
static void writeReproWordsR6_N64(unsigned long,byte,byte) __attribute__((optimize("no-tree-reassoc")));
#endif

#if defined(ENABLE_GBX) && defined(ENABLE_FLASH)
static void writeReproBufferR8_GBA(unsigned long,byte,bool) __attribute__((optimize("no-ivopts")));
void read369in1(byte,byte) __attribute__((optimize("no-split-wide-types")));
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
static void readMappedBanksR89_MSX(uint16_t,uint8_t,uint8_t,uint16_t) __attribute__((optimize("no-move-loop-invariants")));
#endif

#endif
