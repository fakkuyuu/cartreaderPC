// SPDX-License-Identifier: GPL-3.0-or-later
#include "SdLogBulk.h"
#include <cassert>
#include <cstdio>
#include <string>

static std::string events;
static bool ok;
static bool openSelectedFileForRead() { events += 'R'; return ok; }
static bool openNamedOutputFile() { events += 'W'; return ok; }
static void reportMissingFile() { events += 'M'; }
[[noreturn]] static void fatalSdError() { events += 'S'; throw 1; }
[[noreturn]] static void fatalCreateFileError() { events += 'C'; throw 1; }
#include "opens.h"

static void verifyOpen(void (*openFile)(), const char* success, const char* failure) {
  for (int i = 0; i < 2; ++i) {
    ok = i;
    events.clear();
    try {
      openFile();
      events += 'D';  // success body
    } catch (int) {
      events += 'X';  // fatal reset
    }
    assert(events == (ok ? success : failure));
  }
}

int main() {
  verifyOpen(requireSelectedFileForRead, "RD", "RSX");
  verifyOpen(requireOutputOrSdError, "WD", "WSX");
  verifyOpen(requireOutputOrCreateError, "WD", "WCX");
  for (int i = 0; i < 2; ++i) {
    ok = i;
    events.clear();
    if (openSelectedOrReportMissing()) events += 'D';
    events += 'T';  // both paths return to the caller
    assert(events == (ok ? "RDT" : "RMT"));
  }

  const std::string log = "OSCR previous entry\r\nOther entry\r\nOSCR new entry\r\n";
  for (size_t end = 0; end <= log.size(); ++end) {
    SdLogLastHeader cache, fresh;
    cache.feedBlock(reinterpret_cast<const uint8_t*>(log.data()), end);
    cache.reset();
    assert(cache.scannedBytes() == 0 && cache.copyStart() == 0);
    for (char c : log) {
      cache.feed(c);
      fresh.feed(c);
      assert(cache.scannedBytes() == fresh.scannedBytes());
      assert(cache.copyStart() == fresh.copyStart());
    }
  }
  printf("PASS 8 file open paths and %zu log reset positions\n", log.size()+1);
}
