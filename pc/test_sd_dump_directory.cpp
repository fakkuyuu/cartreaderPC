// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdDumpDirectory.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

struct Volume {
  bool dedicated, enterOk, leaveOk, mkdirOk, existsOk, chdirOk;
  std::string trace;
  bool physicalDedicatedSpi() { trace += 'q'; return dedicated; }
  bool setPhysicalDedicatedSpi(bool enabled) {
    trace += enabled ? '+' : '-';
    if (enabled ? !enterOk : !leaveOk) return false;
    dedicated = enabled;
    return true;
  }
  bool mkdir(const char* p, bool parents) {
    assert(!strcmp(p, "GBA/ROM/GAME/226") && parents);
    trace += 'm'; return mkdirOk;
  }
  bool exists(const char* p) {
    assert(!strcmp(p, "GBA/ROM/GAME/226"));
    trace += 'e'; return existsOk;
  }
  bool chdir(const char* p) {
    assert(!strcmp(p, "GBA/ROM/GAME/226"));
    trace += 'c'; return chdirOk;
  }
};
int main() {
  unsigned cases = 0, leanCases = 0;
  for (unsigned mask = 0; mask < 256; ++mask) {
    const bool allow = mask & 1, initial = mask & 2, profile = mask & 4;
    Volume v = {initial, bool(mask & 8), bool(mask & 16), bool(mask & 32),
                bool(mask & 64), bool(mask & 128), ""};
    const bool changed = allow && !initial && v.enterOk;
    const bool available = v.mkdirOk || v.existsOk;
    std::string expected;
    if (allow) { expected += 'q'; if (!initial) expected += '+'; }
    expected += 'm'; if (!v.mkdirOk) expected += 'e'; if (available) expected += 'c';
    if (changed) expected += '-';
    const SdDumpDirStatus status = changed && !v.leaveOk ? SD_DUMP_DIR_RESTORE_FAILED :
        !available ? SD_DUMP_DIR_MKDIR_FAILED : !v.chdirOk ? SD_DUMP_DIR_CHDIR_FAILED : SD_DUMP_DIR_OK;
    // Check micros wraparound and disabled-profile paths.
    for (unsigned repeat = 0; repeat < 2; ++repeat) {
      v.dedicated = initial; v.trace.clear();
      uint32_t tick = repeat ? 0xfffffff0UL : 10; unsigned clocks = 0;
      SdDumpDirReport report = {};
      auto result = sdPrepareDumpDirectory(v, "GBA/ROM/GAME/226", allow, profile,
          [&]() -> uint32_t { ++clocks; uint32_t t = tick; tick += 100; return t; }, report);
      assert(result == status && v.trace == expected);
      assert(report.dedicated == (allow && (initial || changed)));
      assert(report.mkdirUs == (profile ? 100U : 0U));
      assert(report.chdirUs == (profile ? 100U : 0U));
      assert(clocks == (profile ? 3U : 0U));
      assert(v.dedicated == (initial || (changed && !v.leaveOk)));
      ++cases;
    }
    // The clock-free overload must preserve every filesystem/SPI outcome.
    // Profile is irrelevant here, so exercise each of the 128 states once.
    if (!profile) {
      v.dedicated = initial; v.trace.clear();
      const auto result = sdPrepareDumpDirectory(v, "GBA/ROM/GAME/226", allow);
      assert(result == status && v.trace == expected);
      assert(v.dedicated == (initial || (changed && !v.leaveOk)));
      ++leanCases;
    }
  }
  unsigned pathCases = 0;
  auto check = [&](const char* cwd, const char* dir, const char* name, bool expected) {
    assert(sdDumpCwdMatches(cwd, dir, name) == expected); ++pathCases;
  };
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "GAME.gba", true);
  check("/GBA/ROM/GAME/225", "GBA/ROM/GAME/226", "GAME.gba", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "/GAME.gba", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "sub/GAME.gba", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "sub\\GAME.gba", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", ".", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "..", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", ".x", true);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "..x", true);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "...", true);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "", false);
  check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", nullptr, false);
  check(nullptr, "GBA/ROM/GAME/226", "GAME.gba", false);
  check("GBA/ROM/GAME/226", "GBA/ROM/GAME/226", "GAME.gba", false);
  check("/GBA/ROM/GAME/226", nullptr, "GAME.gba", false);
  check("/", "", "GAME.gba", false);
  for (unsigned n = 1; n <= 300; ++n) {
    std::string name(n, 'x');
    check("/GBA/ROM/GAME/226", "GBA/ROM/GAME/226", name.c_str(),
          n + strlen("/GBA/ROM/GAME/226") + 2 <= 260);
  }
  std::printf("PASS: %u timed directory cases; %u clock-free directory cases; %u path checks\n",
              cases, leanCases, pathCases);
}
