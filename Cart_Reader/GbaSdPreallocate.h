// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Do not reserve space on an existing nonempty file or an unsupported path.
// A failed allocation may have changed the FAT or directory entry. Do not
// silently continue with the same handle after any failed attempted reserve.
enum GbaSdPreallocStatus : uint8_t {
  GBA_SD_PREALLOC_SKIP, GBA_SD_PREALLOC_READY, GBA_SD_PREALLOC_FAILED
};

template<class File>
static GbaSdPreallocStatus gbaSdPreallocate(File& file, uint32_t total) {
  if (!total || (total & 511UL) || !file.isOpen() || !file.isFile() ||
      !file.isWritable() || file.curPosition() != 0 || file.dataLength() != 0)
    return GBA_SD_PREALLOC_SKIP;
  if (file.getWriteError() || !file.preAllocate(total) ||
      file.dataLength() < total || !file.seekSet(0) ||
      file.curPosition() != 0 || file.getWriteError())
    return GBA_SD_PREALLOC_FAILED;
  return GBA_SD_PREALLOC_READY;
}

// Existing 20-step progress renderer emits every crossed threshold when
// called. Check every 16 KiB and at the exact end for the SD fast path.
static inline bool gbaSdProgressDue(uint32_t processed, uint32_t total) {
  return !(processed & 16383UL) || processed >= total;
}
