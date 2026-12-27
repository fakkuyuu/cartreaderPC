// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

// A single dump is in flight. Snapshot its name at mkdir, since folder,
// filePath and the current working directory change during verification.
struct DumpFailure {
  char path[64];    // same upper bound as the physical working directory
  bool failed, pc;

  void begin(const char* name, bool created, bool remote) {
    path[0] = 0;
    failed = false;
    pc = remote;
    if (!created || !name) return;
    if (*name == '/') ++name;
    const size_t length = strlen(name);
    if (length > sizeof(path) - 2) return;
    const char* number = strrchr(name, '/');
    if (!number || !number[1]) return;
    ++number;
    for (; *number; ++number)
      if (*number < '0' || *number > '9') return;
    path[0] = '/';
    memcpy(path + 1, name, length + 1);
  }

  // Consume once. A later error (or another storage mode) must not be able to
  // mark a successful dump. The PC verifies ownership independently.
  template<class Volume, class Notify>
  bool finish(bool remote, Volume& volume, Notify notify) {
    if (!path[0]) return true;
    bool ok = true;
    if (failed && pc == remote) {
      if (pc) notify(path + 1);
      else ok = mark(volume);
    }
    path[0] = 0;
    return ok;
  }

 private:
  // SdFat creates the new entry exclusively, never replacing an existing one.
  // Use absolute paths, even if the last operation was a DB lookup at root.
  template<class Volume>
  bool mark(Volume& volume) const {
    char target[sizeof(path) + sizeof("_DUMPFAIL") - 1];
    const size_t length = strlen(path);
    memcpy(target, path, length);
#ifdef __AVR__
    memcpy_P(target + length, PSTR("_DUMPFAIL"), sizeof("_DUMPFAIL"));
#else
    memcpy(target + length, "_DUMPFAIL", sizeof("_DUMPFAIL"));
#endif
    return volume.rename(path, target);
  }
};
