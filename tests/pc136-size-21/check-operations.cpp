// Exercise the actual wrappers with changing file metadata and both text overloads.
#include <cassert>
#include <cstdint>
#include <vector>

static int foldern, savedFolder, reads;
static unsigned long fileSize;
void EEPROM_readAnything(int address, int& result) {
  assert(address == 0 && &result == &foldern);
  ++reads;
  result = savedFolder;
}

struct File {
  uint32_t size;
  unsigned queries;
  int32_t step;
  uint32_t fileSize() { ++queries; return size; }
  bool seekCur(int32_t n) { step = n; return false; }
} myFile;

struct __FlashStringHelper { int id; };
static std::vector<int> events;
void delay(unsigned long) { assert(false); }
void display_Clear() { events.push_back(1); }
void display_Update() { events.push_back(2); }
void println_Msg(const char* s) { assert(!s[0]); events.push_back(3); }
void println_Msg(const __FlashStringHelper* s) { events.push_back(s->id); }
void print_Msg(const __FlashStringHelper* s) { events.push_back(-s->id); }

#include "CompactUi.h"
#include "CompactOperations.h"

int main() {
  for (int n : {-32768, 0, 1, 32767, -1}) {
    savedFolder = n;
    loadDumpFolderNumber();
    assert(foldern == n);
  }
  assert(reads == 5);
  for (uint32_t n : {0U, 65535U, 65536U, 0xffffffffU, 1U}) {
    myFile.size = n;
    storeCurrentFileSize();
    assert(fileSize == n);
  }
  assert(myFile.queries == 5);
  for (int n = 0; n <= 255; ++n) {
    skipDatabaseBytes(n);
    assert(myFile.step == n);
  }
  const __FlashStringHelper label{4};
  clearAndPrintFlash(&label);
  clearAndPrintFlashLine(&label);
  clearAndRefreshFlashLine(&label);
  printEmptyRamLine();
  printAndRefresh(&label);
  assert(events == std::vector<int>({1,-4,1,4,1,4,2,3,-4,2}));
}
