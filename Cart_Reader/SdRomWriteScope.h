// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include "GbaSdPreallocate.h"

// Opt in only for a single, sequential ROM stream of exact known length.
// No buffer or static state; never change the PC or unsupported file path.
struct SdRomWriteScope {
  uint32_t expected = 0;
  bool restoreShared = false;

  template<class File, class Volume>
  GbaSdPreallocStatus begin(File& file, Volume& volume, uint32_t size,
                            bool allowDedicated) {
    if (file.isPc() || !size || (size & 511UL) || !file.isOpen() ||
        !file.isFile() || file.curPosition() || file.fileSize())
      return GBA_SD_PREALLOC_SKIP;
    restoreShared = allowDedicated && !volume.physicalDedicatedSpi() &&
                    volume.setPhysicalDedicatedSpi(true);
    const GbaSdPreallocStatus status = file.preallocatePhysicalRom(size);
    if (status == GBA_SD_PREALLOC_READY) {
      expected = size;
      return status;
    }
    // Failed reservation may have changed the FAT/length. Stop on failure;
    // a skipped allocation leaves the untouched legacy handle open.
    if (status == GBA_SD_PREALLOC_FAILED) file.closePhysicalDumpChecked();
    if (!restore(volume)) {
      if (status == GBA_SD_PREALLOC_SKIP) file.closePhysicalDumpChecked();
      return GBA_SD_PREALLOC_FAILED;
    }
    return status;
  }

  template<class Volume>
  bool restore(Volume& volume) {
    if (!restoreShared) return true;
    if (!volume.setPhysicalDedicatedSpi(false)) return false;
    restoreShared = false;
    return true;
  }

  template<class File, class Volume>
  bool finish(File& file, Volume& volume) {
    if (!expected) { file.close(); return true; }
    const bool complete = file.curPosition() == expected && file.fileSize() == expected;
    const bool closed = file.closePhysicalDumpChecked();
    const bool restored = restore(volume);
    expected = 0;
    return complete && closed && restored;
  }
};
