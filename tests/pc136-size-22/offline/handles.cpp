// Host check for the real file declarations. Only construction, ownership and
// destruction are exercised. No SdFat data transfer or PC calls are mocked here.
#include <cassert>
#include <cstring>
#include <new>
#include "PcStorage.h"
int PhysicalFsFile::live = 0;
static int closed;
void PcFsFile::close() { ++closed; }
int PcFsFile::read() { return -1; }
size_t PcFsFile::write(uint8_t) { return 0; }
size_t PcFsFile::write(const uint8_t*,size_t) { return 0; }
void PcFsFile::flush() {}
int HybridFsFile::read() { return -1; }
int HybridFsFile::peek() { return -1; }
int HybridFsFile::available() { return local.marker; }
size_t HybridFsFile::write(uint8_t) { return 0; }
size_t HybridFsFile::write(const uint8_t*,size_t) { return 0; }
void HybridFsFile::flush() {}
bool HybridFsFile::open(const char*, uint8_t value) {
  assert(!pc && !local.marker && !remote.isOpen() && !remote.isDir() && !remote.isHidden());
  assert(!remote.fileSize() && !remote.position() && !remote.available());
  local.marker = value;
  pc = true;
  return true;
}

int main() {
  alignas(HybridFsFile) unsigned char slots[3][sizeof(HybridFsFile)];
  HybridFsFile* files[3];
  for (int pass=0; pass<2; ++pass) {
    if (!pass) std::memset(slots, 0xa5, sizeof slots);
    for (int i=0; i<3; ++i) {
      files[i] = new (slots[i]) HybridFsFile;
      assert(!files[i]->isPc() && files[i]->open("", i+7));
      assert(PhysicalFsFile::live==i+1);
    }
    for (int i=2; i>=0; --i) {
      assert(files[i]->isPc() && files[i]->available()==i+7);
      files[i]->~HybridFsFile();
      assert(PhysicalFsFile::live==i);
    }
    assert(closed==3*(pass+1));
  }
}
