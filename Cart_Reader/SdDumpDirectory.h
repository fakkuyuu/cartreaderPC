// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>

enum SdDumpDirStatus : uint8_t {
  SD_DUMP_DIR_OK, SD_DUMP_DIR_MKDIR_FAILED,
  SD_DUMP_DIR_CHDIR_FAILED, SD_DUMP_DIR_RESTORE_FAILED
};
struct SdDumpDirReport {
  uint32_t mkdirUs, chdirUs;
  bool dedicated;
};

// The caller must exclude other devices on hardware SPI. Do not touch the
// display during this scope. Preserve existing mkdir/exists/chdir semantics
// and restore the original SPI mode before returning, including on error.
template<class Volume, class Clock>
static SdDumpDirStatus sdPrepareDumpDirectory(Volume& sd, const char* path,
    bool allowDedicated, bool profile, Clock now, SdDumpDirReport& report) {
  const bool wasDedicated = allowDedicated && sd.physicalDedicatedSpi();
  const bool changed = allowDedicated && !wasDedicated && sd.setPhysicalDedicatedSpi(true);
  report = {0, 0, wasDedicated || changed};
  const uint32_t started = profile ? now() : 0;
  const bool available = sd.mkdir(path, true) || sd.exists(path);
  const uint32_t afterMkdir = profile ? now() : 0;
  const bool entered = available && sd.chdir(path);
  if (profile) {
    report.mkdirUs = afterMkdir - started;
    report.chdirUs = now() - afterMkdir;
  }
  if (changed && !sd.setPhysicalDedicatedSpi(false)) return SD_DUMP_DIR_RESTORE_FAILED;
  if (!available) return SD_DUMP_DIR_MKDIR_FAILED;
  if (!entered) return SD_DUMP_DIR_CHDIR_FAILED;
  return SD_DUMP_DIR_OK;
}

// Only the immediate post-chdir dump creation path may use the native CWD.
// Reject non-leaf names and a mismatched tracked directory before opening.
static inline bool sdDumpCwdMatches(const char* cwd, const char* directory,
                                    const char* name) {
  if (!cwd || cwd[0] != '/' || !directory || !*directory || !name || !*name) return false;
  if (strcmp(cwd + 1, directory) || strchr(name, '/') || strchr(name, '\\') ||
      !strcmp(name, ".") || !strcmp(name, "..")) return false;
  return strlen(cwd) + strlen(name) + 2 <= 260;
}
