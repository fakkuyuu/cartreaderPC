#pragma once

// Called after the global file object and counters have been declared.
// Read the current values on every request, including retries and file changes.
static void __attribute__((noinline, noclone)) loadDumpFolderNumber() {
  EEPROM_readAnything(0, foldern);
}

static void __attribute__((noinline, noclone)) storeCurrentFileSize() {
  fileSize = myFile.fileSize();
}

// Only small, positive, constant offsets in the text database readers.
static void __attribute__((noinline, noclone)) skipDatabaseBytes(uint8_t count) {
  myFile.seekCur(count);
}

void display_Clear();
void println_Msg(const char*);

// The RAM-string overload has different wrapping and log behaviour from FS().
static void __attribute__((noinline, noclone)) printEmptyRamLine() {
  println_Msg("");
}

static void __attribute__((noinline, noclone)) clearAndPrintFlash(const __FlashStringHelper* text) {
  display_Clear();
  print_Msg(text);
}

static void __attribute__((noinline, noclone)) clearAndPrintFlashLine(const __FlashStringHelper* text) {
  display_Clear();
  println_Msg(text);
}

static void __attribute__((noinline, noclone)) clearAndRefreshFlashLine(const __FlashStringHelper* text) {
  display_Clear();
  printLineAndRefresh(text);
}
