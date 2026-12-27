// SPDX-License-Identifier: GPL-3.0-or-later
#include <cassert>
#include <cstdio>
#include <string>
#include "../Cart_Reader/DumpFailure.h"

struct Volume {
  int calls = 0;
  std::string from, to;
  bool allow = true;
  bool rename(const char* src, const char* dst) {
    ++calls;
    from = src;
    to = dst;
    return allow;
  }
};

int main() {
  unsigned count = 0;
  for (const std::string& name : {std::string("GB/ROM/Test/0"), std::string("SNES/SAVE/Title/246"),
       std::string("PCE/RAM/32767"), std::string("NES/SAVE/") + std::string(51, 'A') + "/9"}) {
    for (unsigned i = 0; i < 64; ++i) {
      const bool created = i & 1, pc = i & 2, fail = i & 4, endPc = i & 8;
      Volume volume;
      volume.allow = i & 16;
      std::string source = (i & 32 ? "/" : "") + name;
      DumpFailure state = {};
      state.begin(source.c_str(), created, pc);
      source = "GB/ROM/Other/87";
      state.failed = fail;
      std::string message;
      auto send = [&](const char* p) { message += p; };
      bool act = created && fail && pc == endPc;
      bool rename = act && !pc;
      bool result = state.finish(endPc, volume, send);
      assert(result == (!rename || volume.allow));
      assert(message == (act && pc ? name : ""));
      assert(volume.calls == int(rename));
      if (rename) {
        assert(volume.from == "/" + name);
        assert(volume.to == "/" + name + "_DUMPFAIL");
      }
      state.failed = true;
      assert(state.finish(pc, volume, send));
      assert(volume.calls == int(rename));
      assert(message == (act && pc ? name : ""));
      ++count;
    }
  }
  for (const char* invalid : {"NP", "NES/ROM", "N64/MPK", "GBA/ROM/T/", "GB/ROM/T/1_DUMPFAIL",
       "NES/SAVE/1234567890123456789012345678901234567890123456789012/9", "GB/ROM/T/-1"}) {
    DumpFailure state = {};
    state.begin("MD/ROM/T/7", true, false);
    state.begin(invalid, true, false);
    state.failed = true;
    Volume volume;
    assert(state.finish(false, volume, [](const char*) { assert(false); }));
    assert(volume.calls == 0);
    ++count;
  }
  printf("%u folder transitions passed\n", count);
}
