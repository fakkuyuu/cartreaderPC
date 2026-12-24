#pragma once

// On GCC 15.2 each shared clear/print path costs 34 B, including a
// temporary save of the text pointer across display_Clear(). Keep these
// operations and the less frequent storage calls inline in sparse builds.
#if (defined(ENABLE_GBX) + defined(ENABLE_N64) + defined(ENABLE_NES) + \
     defined(ENABLE_SMS) + defined(ENABLE_MSX) + defined(ENABLE_SFM)) >= 4
#define PC136_MENU_FN __attribute__((noinline, noclone))
#else
#define PC136_MENU_FN inline __attribute__((always_inline))
#endif

// Called after the global file object and counters have been declared.
// Read the current values on every request, including retries and file changes.
static PC136_MENU_FN void loadDumpFolderNumber() {
  EEPROM_readAnything(0, foldern);
}

// The size can stay in registers with a single consumer. In particular,
// forcing an out-of-line store for PCE alone adds four bytes of static RAM.
#if defined(ENABLE_N64) && (defined(ENABLE_FLASH) || defined(ENABLE_PCE) || defined(ENABLE_SV))
static void __attribute__((noinline, noclone)) storeCurrentFileSize()
#else
static inline void __attribute__((always_inline)) storeCurrentFileSize()
#endif
{
  fileSize = myFile.fileSize();
}

// Only small, positive, constant offsets in the text database readers.
static PC136_MENU_FN void skipDatabaseBytes(uint8_t count) {
  myFile.seekCur(count);
}

void display_Clear();
void println_Msg(const char*);

// The RAM-string overload has different wrapping and log behaviour from FS().
static PC136_MENU_FN void printEmptyRamLine() {
  println_Msg("");
}

static PC136_MENU_FN void clearAndPrintFlash(const __FlashStringHelper* text) {
  display_Clear();
  print_Msg(text);
}

static PC136_MENU_FN void clearAndPrintFlashLine(const __FlashStringHelper* text) {
  display_Clear();
  println_Msg(text);
}

static PC136_MENU_FN void clearAndRefreshFlashLine(const __FlashStringHelper* text) {
  display_Clear();
  printLineAndRefresh(text);
}

#undef PC136_MENU_FN
