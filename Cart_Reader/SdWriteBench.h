// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>

// Raw physical SD file benchmark. No cartridge or CRPC transport involved.
// File/Volume/Clock are injected so the exact benchmark can be fault-tested
// on a host. The caller owns buffers, SPI mode, and the exclusive path.
enum SdWriteBenchStatus : uint8_t {
  SD_BENCH_OK, SD_BENCH_OPEN, SD_BENCH_PREALLOC,
  SD_BENCH_WRITE, SD_BENCH_CLOSE, SD_BENCH_VERIFY, SD_BENCH_CLEANUP
};
struct SdWriteBenchResult {
  uint32_t bytes, prepUs, writeUs, elapsedUs, verifyUs, readUs;
  SdWriteBenchStatus status;
};

static inline uint8_t sdBenchPattern(uint16_t i) {
  return uint8_t(i ^ (i >> 8) ^ 0xA5);
}

template <class File, class Volume, class Clock>
static SdWriteBenchResult runSdWriteBench(File& file, Volume& volume,
    const char* path, uint8_t* buffer, uint16_t chunk, uint8_t* verify,
    uint32_t total, bool preallocate, uint8_t createFlags, uint8_t readFlags,
    Clock now) {
  SdWriteBenchResult result = {0, 0, 0, 0, 0, 0, SD_BENCH_OK};
  // Only aligned, nonempty full-chunk writes are valid.
  if (!chunk || (chunk & 511U) || !total || total % chunk) {
    result.status = SD_BENCH_WRITE;
    return result;
  }
  for (uint16_t i = 0; i < chunk; ++i) buffer[i] = sdBenchPattern(i & 511U);
  uint32_t start = now();
  // createFlags must include O_EXCL: never touch a pre-existing file.
  if (!file.open(&volume, path, createFlags)) {
    result.status = SD_BENCH_OPEN;
    return result;
  }
  if (preallocate && (!file.preAllocate(total) || !file.seekSet(0)))
    result.status = SD_BENCH_PREALLOC;
  result.prepUs = now() - start;

  start = now();
  if (result.status == SD_BENCH_OK) {
    for (uint32_t done = 0; done < total; done += chunk) {
      // Unique sector numbers catch dropped, duplicated or reordered sectors.
      // Tagging cost is outside writeUs, but included in elapsedUs.
      for (uint16_t i = 0; i < chunk; i += 512) {
        uint32_t sector = (done + i) >> 9;
        for (uint8_t j = 0; j < 4; ++j) {
          buffer[i + j] = uint8_t(sector);
          sector >>= 8;
        }
      }
      const uint32_t began = now();
      const size_t count = file.write(buffer, chunk);
      result.writeUs += now() - began;
      result.bytes += count;
      if (count != chunk) {
        result.status = SD_BENCH_WRITE;
        break;
      }
    }
  }
  uint32_t began = now();
  if (!file.sync() || file.getWriteError()) result.status = SD_BENCH_WRITE;
  const bool closed = file.close();
  result.writeUs += now() - began;
  result.elapsedUs = now() - start;
  if (!closed) {
    result.status = SD_BENCH_CLOSE;
    return result;  // Leave the exclusive file for inspection; no unsafe remove.
  }

  if (result.status == SD_BENCH_OK) {
    began = now();
    if (!file.open(&volume, path, readFlags)) {
      result.status = SD_BENCH_VERIFY;
    } else {
      if (file.fileSize() != total) result.status = SD_BENCH_VERIFY;
      for (uint32_t sector = 0; result.status == SD_BENCH_OK && sector < (total >> 9); ++sector) {
        const uint32_t readStarted = now();
        const int count = file.read(verify, 512);
        result.readUs += now() - readStarted;
        if (count != 512) {
          result.status = SD_BENCH_VERIFY;
          break;
        }
        uint32_t tag = sector;
        for (uint16_t i = 0; i < 512; ++i) {
          const uint8_t expected = i < 4 ? uint8_t(tag) : sdBenchPattern(i);
          if (i < 4) tag >>= 8;
          if (verify[i] != expected) {
            result.status = SD_BENCH_VERIFY;
            break;
          }
        }
      }
      if (!file.close()) {
        result.status = SD_BENCH_CLOSE;
        return result;
      }
    }
    result.verifyUs = now() - began;
  }
  // Only this trial's exclusively created, closed file may be removed.
  if (!volume.remove(path)) result.status = SD_BENCH_CLEANUP;
  return result;
}
