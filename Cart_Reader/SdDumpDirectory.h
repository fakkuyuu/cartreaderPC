// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Native SdFat adaptation of the phase-41 untimed directory helper.
// Only enable dedicated SPI when the display is on a different bus.
// Never display or write logs while this temporary SPI mode is active.
enum SdDumpDirStatus : uint8_t {
  SD_DUMP_DIR_OK, SD_DUMP_DIR_MKDIR_FAILED,
  SD_DUMP_DIR_CHDIR_FAILED, SD_DUMP_DIR_RESTORE_FAILED
};
template<class Volume>
static SdDumpDirStatus sdPrepareDumpDirectory(Volume& sd, const char* path,
                                               bool allowDedicated) {
  const bool wasDedicated = allowDedicated && sd.isDedicatedSpi();
  const bool changed = allowDedicated && !wasDedicated && sd.setDedicatedSpi(true);
  const bool available = sd.mkdir(path, true) || sd.exists(path);
  const bool entered = available && sd.chdir(path);
  if (changed && !sd.setDedicatedSpi(false)) return SD_DUMP_DIR_RESTORE_FAILED;
  if (!available) return SD_DUMP_DIR_MKDIR_FAILED;
  if (!entered) return SD_DUMP_DIR_CHDIR_FAILED;
  return SD_DUMP_DIR_OK;
}
