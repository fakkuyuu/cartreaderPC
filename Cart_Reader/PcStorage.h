// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include <SdFat.h>
#include "GbaSdPreallocate.h"

// Firmware-only PCE/WS fast transport; 0 retains the phase-43 PC path.
#ifndef OPTION_PCE_WS_PC_2M
#define OPTION_PCE_WS_PC_2M 1
#endif

// Preserve native SdFat types before the OSCR compatibility macros below.
using PhysicalFsFile = ::FsFile;
using PhysicalSdFs = ::SdFs;
struct SdCrcAlignmentReport;
namespace PcLink {
// GBA-only repair digest callback, with a temporary 256-entry RAM CRC32 table.
using GbaRepairDigest = uint32_t (*)(uint32_t, const uint32_t*);
enum RetryProfile : uint8_t {
  RETRY_PROFILE_GBA = 0,
  RETRY_PROFILE_SNES = 11,
  RETRY_PROFILE_SNES_EXPERIMENTAL = 13,
  RETRY_PROFILE_MD = 14,
  RETRY_PROFILE_N64 = 15,
  RETRY_PROFILE_MD_WIDE = 42, // caller owns 128 checksum slots; legacy fallback is safe
  // Local aliases, never new wire IDs: existing EXEs receive GBA/MD frames.
  RETRY_PROFILE_PCE = 52,    // GBA short CRC32 frames with callback ROM mapping
  RETRY_PROFILE_WS = 53     // MD 64 KiB maximum; callback ROM and checksum only
};
// Sampled heap/stack gap, not a stack watermark or total allocator free space.
enum RamStage : uint8_t { RAM_MENU, RAM_PROTOCOL, RAM_LIST_OPEN, RAM_LIST_ENTRY,
  RAM_COPY_OPEN, RAM_SD_READ, RAM_PC_WRITE, RAM_TRANSFER, RAM_CACHE, RAM_COMMAND,
  RAM_PRESS_BUTTON, RAM_IDLE };
int16_t sampleRam(uint8_t stage);
void reportRam(uint8_t stage);
uint16_t call(uint8_t op, uint16_t count);
void start();
bool tryStart(uint16_t timeoutMs = 1500);
bool connected();
bool usingPcStorage();
bool hasHostSnesLookup();
// Shared existing IEEE byte table. RAM copy is scoped to a local CRC pass.
const uint32_t* crc32FlashTable();
uint32_t* acquireSdCrc32RamTable();
// Shared physical SD scope; caller checks dedicated SPI and sequential ROM.
// Release before host RPC, database access or menu input.
uint8_t* acquireSdFastPrefetch(bool ramCrc, bool borrowPc);
const uint32_t* sdFastPrefetchRamTable();
void releaseSdFastPrefetch(uint8_t* extra);
uint32_t* acquireSdCrc32AlignedRamTable(void*& allocation, SdCrcAlignmentReport& report);
uint32_t hostTime();
void writeDumpTimestamp(Print& target, const __FlashStringHelper* label, uint32_t stamp);
bool takeCancelRequest();
void setPcStorage(bool enabled);
bool enterDumpBaud();
bool leaveDumpBaud();
void streamWrite(uint8_t handle, uint32_t offset, const uint8_t* source, uint16_t count);
bool streamCheckpoint(uint8_t handle, uint32_t expectedEnd, bool& cancelled);
uint8_t streamCheckpointBlocks();
void profileBegin();
uint32_t profileReadStart();
void profileReadEnd(uint32_t start);
void profileEnd();
void activityBlinking();
void stop();
void resetAfterHostLoss();
bool detachToPhysical();
void menuReady();
void pressButtonReady();
void put32(uint8_t* p, uint32_t v);
uint32_t get32(const uint8_t* p);
}

// Positional I/O and a 256-byte cache avoid a USB round trip per ROM byte.
class PcFsFile : public Stream {
  uint8_t handle = 0, kind = 0;
  uint32_t pos = 0, size = 0, base = 0;
  uint16_t used = 0;
  uint8_t pendingBlocks = 0;
  bool dirty = false, writable = false;
  void claimCache();
  void advanceWritePosition(size_t count) __attribute__((noinline));
  void checkpointFrame(uint32_t expectedEnd);
  void finishCheckpoint(uint32_t expectedEnd);
  bool metadata(uint16_t n);
 public:
  PcFsFile() = default;
  PcFsFile(const PcFsFile&) = delete;
  PcFsFile& operator=(const PcFsFile&) = delete;
  PcFsFile(PcFsFile&& other);
  PcFsFile& operator=(PcFsFile&& other);
  ~PcFsFile() { close(); }
  using Print::write;
  bool open(const char* path, uint8_t flags = O_READ);
  bool openNext(PcFsFile* dir, uint8_t flags = O_READ);
  void close();
  void flush();
  bool sync() { flush(); return true; }
  operator bool() const { return handle != 0; }
  bool romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), bool snes = false, bool experimental = false, PcLink::GbaRepairDigest repairDigest = nullptr);
  bool romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), PcLink::RetryProfile profile, void (*roundStarted)(uint8_t), bool fallbackBeforePayload = false, void (*progress)(uint32_t) = nullptr, PcLink::GbaRepairDigest repairDigest = nullptr) __attribute__((noinline,noclone));
  bool isOpen() const { return handle != 0; }
  bool isDir() const { return kind & 1; }
  bool isFile() const { return handle && !isDir(); }
  bool isHidden() const { return kind & 2; }
  uint32_t fileSize() const { return size; }
  uint32_t curPosition() const { return pos; }
  uint32_t position() const { return pos; }
  int available() override { return pos < size ? (int)min(size-pos, 32767UL) : 0; }
  int read() override;
  int peek() override { int c=read(); if(c>=0) --pos; return c; }
  int read(void* dst, size_t n);
  size_t write(uint8_t b) override;
  size_t write(const uint8_t* src, size_t n) override;
  bool seekSet(uint32_t p);
  bool seek(uint32_t p) { return seekSet(p); }
  bool seekCur(int32_t p) { return seekSet(pos+p); }
  bool findRecord(uint8_t field, const char* key1, const char* key2 = nullptr, bool* unique = nullptr);
  void rewind();
  int fgets(char* dst, int n, const char* delimiters = nullptr);
  size_t getName(char* dst, size_t n);
  bool rename(const char* name);
  static void dateTimeCallback(void (*)(uint16_t*,uint16_t*)) {}
};
using PcSdFile = PcFsFile;
class PcSdFs {
 public:
  bool begin(uint8_t) { PcLink::start(); return true; }
  bool chdir(const char* path = "/");
  bool mkdir(const char* path, bool parents = true);
  bool exists(const char* path);
  bool remove(const char* path);
  PcFsFile open(const char* path, uint8_t flags = O_READ) {
    PcFsFile f; f.open(path, flags); return f;
  }
};

class HybridFsFile : public Stream {
  bool pc = false;
  PcFsFile remote;
  PhysicalFsFile local;
 public:
#if defined(__AVR_ATmega2560__) && defined(__GNUC__) && !defined(__clang__)
  // Share the construction code. Each handle still owns its two file objects.
  HybridFsFile() __attribute__((noinline, noclone)) {}
  // Share teardown too. The local and remote members still clean up in
  // reverse construction order. An explicit close here would run twice.
  ~HybridFsFile() __attribute__((noinline, noclone)) {}
#else
  HybridFsFile() = default;
#endif
  HybridFsFile(const HybridFsFile&) = delete;
  HybridFsFile& operator=(const HybridFsFile&) = delete;
  HybridFsFile(HybridFsFile&& other);
  HybridFsFile& operator=(HybridFsFile&& other);
  using Print::write;
  bool open(const char* path, uint8_t flags = O_READ);
  // Scoped native relative creation: caller must have successfully changed to directory.
  bool openPhysicalDumpFile(const char* directory, const char* name);
  // FASTCRC must not approve a dump after a sync or close failure.
  bool closePhysicalDumpChecked();
  bool openNext(HybridFsFile* dir, uint8_t flags = O_READ);
  void close(); void flush(); bool sync();
  operator bool() const;
  bool isOpen() const; bool isDir() const; bool isFile() const; bool isHidden() const;
  bool isPc() const { return pc; }
  GbaSdPreallocStatus preallocatePhysicalRom(uint32_t size);
  bool romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), bool snes = false, bool experimental = false, PcLink::GbaRepairDigest repairDigest = nullptr) {
    return pc && remote.romRetry2M(length, beginBlock, readWord, snes, experimental, repairDigest);
  }
  bool romRetry2M(uint32_t length, void (*beginBlock)(uint32_t), void (*readWord)(uint8_t*), PcLink::RetryProfile profile, void (*roundStarted)(uint8_t), bool fallbackBeforePayload = false, void (*progress)(uint32_t) = nullptr) {
    return pc && remote.romRetry2M(length, beginBlock, readWord, profile, roundStarted, fallbackBeforePayload, progress);
  }
  uint32_t fileSize() const; uint32_t curPosition() const; uint32_t position() const;
  int available() override; int read() override; int peek() override; int read(void* dst, size_t n);
  size_t write(uint8_t b) override; size_t write(const uint8_t* src, size_t n) override;
  bool seekSet(uint32_t p); bool seek(uint32_t p); bool seekCur(int32_t p);
  bool findRecord(uint8_t field, const char* key1, const char* key2 = nullptr, bool* unique = nullptr);
  void rewind(); int fgets(char* dst, int n, const char* delimiters = nullptr);
  size_t getName(char* dst, size_t n); bool rename(const char* name);
  static void dateTimeCallback(void (*callback)(uint16_t*,uint16_t*)) { FsDateTime::setCallback(callback); }
};

class HybridSdFs {
  PcSdFs remote;
  PhysicalSdFs local;
  bool physicalReady = false;
  uint16_t copiedFiles = 0;
  bool beginPhysical(uint8_t chipSelect);

 public:
  bool begin(uint8_t chipSelect);
  bool chdir(const char* path = "/");
  bool mkdir(const char* path, bool parents = true);
  bool exists(const char* path); bool remove(const char* path);
  void dumpError();
  void finishDump();
  bool selectPhysical(uint8_t chipSelect);
  void selectPc();
  bool browserRequest(uint8_t chipSelect);
  // Physical SD only. The caller must exclude other hardware SPI devices.
  bool physicalDedicatedSpi();
  bool setPhysicalDedicatedSpi(bool dedicated);
  // Scoped receive/CRC pipeline. No effect in standard SdFat builds.
  void beginPhysicalCrcPipeline(const uint32_t* table);
  void preparePhysicalCrcPipeline(uint8_t* dst, size_t count, uint32_t crc);
  bool takePhysicalCrcPipeline(const uint8_t* data, size_t count, uint32_t& crc);
  uint32_t endPhysicalCrcPipeline(uint32_t* aligned = nullptr, uint8_t* spi = nullptr);
  void preparePhysicalWritePrefetch(const uint8_t* src, uint8_t* dst, uint32_t next,
      void (*run)(const uint8_t*, uint8_t*, uint32_t), bool tight = false);
  bool finishPhysicalWritePrefetch(size_t written);
  bool copyPhysicalToPc(uint8_t chipSelect);
  bool listPhysicalPath(uint8_t chipSelect, const char* path);
  bool copyPhysicalPathToPc(uint8_t chipSelect, const char* path);
  uint8_t physicalErrorCode() { return local.sdErrorCode(); }
  uint8_t physicalErrorData() { return local.sdErrorData(); }
  HybridFsFile open(const char* path, uint8_t flags = O_READ) {
    HybridFsFile file; file.open(path, flags); return file;
  }
};

#define FsFile HybridFsFile
#define SdFile HybridFsFile
#define SdFs HybridSdFs

class PcSerial : public Stream {
  uint8_t output[64], input[64];
  uint8_t out = 0, at = 0, count = 0;
 public:
  using Print::write;
  void begin(unsigned long) { PcLink::tryStart(); }
  void end() { flush(); }
  operator bool() { return true; }
  size_t write(uint8_t c) override;
  int available() override;
  int read() override;
  int peek() override;
  void flush() override;
};
extern PcSerial PcConsole;
void shortDelayMs(uint8_t ms) __attribute__((noinline, noclone));

// Console only. Keep the two Flash-string overloads separate from display and log output.
void pcPrintFlash(const __FlashStringHelper* text) __attribute__((noinline, noclone));
void pcPrintlnFlash(const __FlashStringHelper* text) __attribute__((noinline, noclone));

// PC text output only. A character and an unsigned decimal use different overloads.
void pcMenuChar(char value) __attribute__((noinline, noclone));
void pcMenuRamLine(const char* text) __attribute__((noinline, noclone));

// Cold diagnostic text shared across the sketch and PcStorage.cpp.
namespace SdSharedFlashText {
extern const char fusedBlocks[] PROGMEM;
extern const char fastNoReread[] PROGMEM;
extern const char gbaFastIncomplete[] PROGMEM;
extern const char romCloseFailed[] PROGMEM;
extern const char prepUs[] PROGMEM;
extern const char misses[] PROGMEM;
extern const char elapsedUs[] PROGMEM;
extern const char dedicated[] PROGMEM;
extern const char flashName[] PROGMEM;
extern const char folderFormat[] PROGMEM;
extern const char readUs[] PROGMEM;
extern const char bytes[] PROGMEM;
extern const char ramName[] PROGMEM;
extern const char offName[] PROGMEM;
}

#define SD_SHARED_FLASH(name) \
  (reinterpret_cast<const __FlashStringHelper*>(SdSharedFlashText::name))

// Preserve exact decimal field output; never use these in the transfer kernels.
void pcPrintSdValue(uint32_t value) __attribute__((noinline, noclone));
void pcPrintSdValueLine(uint32_t value) __attribute__((noinline, noclone));
void pcPrintSdMetric(const __FlashStringHelper* label, uint32_t value) __attribute__((noinline, noclone));
void pcPrintSdMetricLine(const __FlashStringHelper* label, uint32_t value) __attribute__((noinline, noclone));

