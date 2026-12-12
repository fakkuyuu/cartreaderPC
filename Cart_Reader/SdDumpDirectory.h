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

// The lean instantiation has no clock, report, timestamps, or arithmetic.
// Both policies use exactly the same filesystem and SPI control below.
struct SdDumpDirNoTiming {
  void begin(bool) {}
  void afterMkdir() {}
  void afterChdir() {}
};

template<class Clock>
class SdDumpDirTiming {
 public:
  SdDumpDirTiming(bool enabled, Clock now, SdDumpDirReport& report)
      : enabled_(enabled), now_(now), report_(report) {}
  void begin(bool dedicated) {
    report_ = {0, 0, dedicated};
    started_ = enabled_ ? now_() : 0;
  }
  void afterMkdir() { afterMkdir_ = enabled_ ? now_() : 0; }
  void afterChdir() {
    if (enabled_) {
      report_.mkdirUs = afterMkdir_ - started_;
      report_.chdirUs = now_() - afterMkdir_;
    }
  }
 private:
  bool enabled_;
  Clock now_;
  SdDumpDirReport& report_;
  uint32_t started_, afterMkdir_;
};

// The caller must exclude other devices on hardware SPI. Do not touch the
// display during this scope. Preserve existing mkdir/exists/chdir semantics
// and restore the original SPI mode before returning, including on error.
template<class Volume, class Timing>
static SdDumpDirStatus sdPrepareDumpDirectoryImpl(Volume& sd, const char* path,
    bool allowDedicated, Timing& timing) {
  const bool wasDedicated = allowDedicated && sd.physicalDedicatedSpi();
  const bool changed = allowDedicated && !wasDedicated && sd.setPhysicalDedicatedSpi(true);
  timing.begin(wasDedicated || changed);
  const bool available = sd.mkdir(path, true) || sd.exists(path);
  timing.afterMkdir();
  const bool entered = available && sd.chdir(path);
  timing.afterChdir();
  if (changed && !sd.setPhysicalDedicatedSpi(false)) return SD_DUMP_DIR_RESTORE_FAILED;
  if (!available) return SD_DUMP_DIR_MKDIR_FAILED;
  if (!entered) return SD_DUMP_DIR_CHDIR_FAILED;
  return SD_DUMP_DIR_OK;
}

template<class Volume>
static SdDumpDirStatus sdPrepareDumpDirectory(Volume& sd, const char* path,
    bool allowDedicated) {
  SdDumpDirNoTiming timing;
  return sdPrepareDumpDirectoryImpl(sd, path, allowDedicated, timing);
}

template<class Volume, class Clock>
static SdDumpDirStatus sdPrepareDumpDirectory(Volume& sd, const char* path,
    bool allowDedicated, bool profile, Clock now, SdDumpDirReport& report) {
  SdDumpDirTiming<Clock> timing(profile, now, report);
  return sdPrepareDumpDirectoryImpl(sd, path, allowDedicated, timing);
}

// Only the immediate post-chdir dump creation path may use the native CWD.
// Reject non-leaf names and a mismatched tracked directory before opening.
static inline bool sdDumpCwdMatches(const char* cwd, const char* directory,
                                    const char* name) {
  if (!cwd || cwd[0] != '/' || !directory || !*directory || !name || !*name) return false;
  if (strcmp(cwd + 1, directory) || strchr(name, '/') || strchr(name, '\\') ||
      (name[0] == '.' && (!name[1] || (name[1] == '.' && !name[2])))) return false;
  return strlen(cwd) + strlen(name) + 2 <= 260;
}
