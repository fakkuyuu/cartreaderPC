// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "GbaSdPreallocate.h"
#include "SdCrc32Avr.h"
#include "SdSpeedMemory.h"
#include "SdFastCrcTightConfig.h"

// Included after the native SdFat objects, sdBuffer and the single CRC table.
#if defined(HW3) && !defined(ENABLE_LCD) && SPI_DRIVER_SELECT == 3 && defined(__AVR_ATmega2560__)
#define SD_STANDALONE_PREFETCH 1
#else
#define SD_STANDALONE_PREFETCH 0
#endif

enum SdRomSum : uint8_t { SD_SUM_NONE, SD_SUM_BYTES, SD_SUM_BE16 };
struct SdRomFastResult {
  uint32_t raw = 0xffffffffUL;
  uint16_t sum = 0;
  bool valid = false;
};
struct SdRomCandidate {
  uint32_t raw;
  uint16_t sum;
  const uint32_t* table;
  bool ram;
};
typedef void (*SdRomKernel)(const uint8_t*, uint8_t*, uint32_t, SdRomCandidate&);

#if defined(__AVR_ATmega2560__)
extern "C" uint32_t gbaSdFastCrcFlash512(const uint8_t*, uint32_t, const uint32_t*);
extern "C" uint32_t sdFastCrcSumFlash512(const uint8_t*, uint32_t, const uint32_t*, uint16_t*);
#define SD_DECLARE_PAIR_KERNEL(name) \
extern "C" uint32_t name(const uint8_t*, uint8_t*, uint16_t, uint32_t, const uint32_t*, uint16_t*);
SD_DECLARE_PAIR_KERNEL(snesSdFastCrcSend512)
SD_DECLARE_PAIR_KERNEL(snesSdFastCrcRamSend512)
SD_DECLARE_PAIR_KERNEL(gbSdFastCrcSend512)
SD_DECLARE_PAIR_KERNEL(gbSdFastCrcRamSend512)
SD_DECLARE_PAIR_KERNEL(mdSdFastCrcSend512)
SD_DECLARE_PAIR_KERNEL(mdSdFastCrcRamSend512)
SD_DECLARE_PAIR_KERNEL(n64SdFastCrcSend512)
SD_DECLARE_PAIR_KERNEL(n64SdFastCrcRamSend512)
#undef SD_DECLARE_PAIR_KERNEL
extern "C" uint32_t gbaSdFastCrcSend512(const uint8_t*, uint8_t*, uint32_t, const uint32_t*);
extern "C" uint32_t gbaSdFastCrcRamSend512(const uint8_t*, uint8_t*, uint32_t, const uint32_t*);
#endif

#if SD_STANDALONE_PREFETCH
struct SdRomSendContext { SdRomKernel kernel; SdRomCandidate* candidate; };
// Only live during the synchronous file.write call. No heap or PC buffer loan.
static SdRomSendContext* sdRomSendContext = nullptr;
static void sdStandaloneSend(const uint8_t* src, uint8_t* dst, uint32_t next) {
  sdRomSendContext->kernel(src, dst, next, *sdRomSendContext->candidate);
}
#endif

// Explicit scope: no global file observer, no changes to saves or flash writes.
// CRC is committed only after a complete write and a uniquely matched callback.
template<bool Fast> class SdStandaloneRom {
  bool restoreShared = false;
  uint8_t* extra = nullptr;
  uint32_t* ramTable = nullptr;
  void release() {
#if SD_STANDALONE_PREFETCH
    sdCrcSpiDriver.finishWritePrefetch(0);
    sdRomSendContext = nullptr;
#endif
    free(extra); extra = nullptr;
    free(ramTable); ramTable = nullptr;
  }
  bool restore() {
    if (!restoreShared) return true;
    restoreShared = false;
    return sd.setDedicatedSpi(false);
  }
  void fail(const __FlashStringHelper* msg) {
    release();
    myFile.close();
    restore();
    print_FatalError(msg);
  }
 public:
  uint32_t total = 0, bytes = 0, raw = 0xffffffffUL;
  uint16_t sum = 0;
  uint8_t* data = sdBuffer;
  bool ready = false;

  void begin(uint32_t size, bool prefetch = true) {
    if (!size || (size & 511UL) || !myFile.isOpen() || !myFile.isFile() ||
        !myFile.isWritable() || myFile.curPosition() || myFile.dataLength())
      fail(F("SD ROM output is not a new empty file"));
    total = size;
#if SD_STANDALONE_PREFETCH
    if (!sd.isDedicatedSpi()) restoreShared = sd.setDedicatedSpi(true);
#else
    (void)prefetch;
#endif
    if (gbaSdPreallocate(myFile, size) != GBA_SD_PREALLOC_READY)
      fail(F("SD ROM preallocate failed"));
#if SD_STANDALONE_PREFETCH
    if (prefetch && sd.isDedicatedSpi())
      extra = static_cast<uint8_t*>(sdSpeedAlloc(512, 1280));
#endif
    if (Fast) ramTable = sdSpeedRamTable(crc_32_tab, 1280);
  }

  bool hasPrefetch() const { return extra != nullptr; }
  void resetBank() { data = sdBuffer; ready = false; }
  void rewindRandom() {
    // Sequential incompatibility: discard the entire speculative stream.
    release();
    if (!myFile.seekSet(0)) fail(F("SD ROM rewind failed"));
    bytes = 0; raw = 0xffffffffUL; sum = 0;
    resetBank();
    if (Fast) ramTable = sdSpeedRamTable(crc_32_tab, 1280);
  }

  void write(uint32_t nextAddress, bool more, SdRomKernel kernel,
             SdRomSum sumMode = SD_SUM_NONE, uint8_t weight = 1,
             bool tight = true) {
    if (bytes > total || total - bytes < 512 || myFile.curPosition() != bytes)
      fail(F("SD ROM block order"));
    SdRomCandidate candidate{raw, 0, ramTable ? ramTable : crc_32_tab, ramTable != nullptr};
    bool hit = false;
#if SD_STANDALONE_PREFETCH
    uint8_t* const next = data == sdBuffer ? extra : sdBuffer;
    const bool safeTable = !Fast || candidate.ram ||
        !(reinterpret_cast<uintptr_t>(candidate.table) & 255U);
    const bool arm = extra && kernel && more && !(nextAddress & 511UL) &&
        total - bytes > 512 && (!tight || safeTable);
    SdRomSendContext ctx{kernel, &candidate};
    if (arm) {
      sdRomSendContext = &ctx;
      sdCrcSpiDriver.prepareWritePrefetch(data, next, nextAddress, sdStandaloneSend, tight);
    }
#else
    (void)nextAddress; (void)more; (void)kernel; (void)tight;
#endif
    const size_t written = myFile.write(data, 512);
#if SD_STANDALONE_PREFETCH
    if (arm) {
      hit = sdCrcSpiDriver.finishWritePrefetch(written);
      sdRomSendContext = nullptr;
    }
#endif
    if (written != 512 || myFile.getWriteError()) fail(F("SD ROM write failed"));
    if (Fast) {
      if (!hit) {
        candidate.sum = 0;
#if defined(__AVR_ATmega2560__)
        if (!ramTable && sumMode == SD_SUM_BYTES)
          candidate.raw = sdFastCrcSumFlash512(data, raw, crc_32_tab, &candidate.sum);
        else
#endif
        {
          if (ramTable) candidate.raw = sdCrc32RamUpdate(data, 512, raw, ramTable);
#if defined(__AVR_ATmega2560__)
          else candidate.raw = gbaSdFastCrcFlash512(data, raw, crc_32_tab);
#else
          else candidate.raw = updateCRC(data, 512, raw);
#endif
          if (sumMode == SD_SUM_BYTES)
            for (uint16_t i = 0; i < 512; ++i) candidate.sum += data[i];
          else if (sumMode == SD_SUM_BE16)
            for (uint16_t i = 0; i < 512; i += 2)
              candidate.sum += (uint16_t(data[i]) << 8) | data[i + 1];
        }
      }
      raw = candidate.raw;
      sum += uint32_t(candidate.sum) * weight;
    }
    bytes += 512;
    ready = hit;
#if SD_STANDALONE_PREFETCH
    if (hit) data = next;
#endif
  }

  void finish(SdRomFastResult& result) {
    release();
    const bool complete = total && bytes == total &&
        myFile.curPosition() == total && myFile.fileSize() == total;
    const bool synced = myFile.sync();
    const bool clean = !myFile.getWriteError();
    const bool closed = myFile.close();
    const bool restored = restore();
    if (!complete || !synced || !clean || !closed || !restored)
      print_FatalError(F("SD ROM incomplete/close failed"));
    result.raw = raw; result.sum = sum; result.valid = Fast;
  }
};

static inline void drawStandaloneRomProgress(uint32_t done, uint32_t total) {
  if (!(done & 16383UL) || done >= total) draw_progressbar(done, total);
}
