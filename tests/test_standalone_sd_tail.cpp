// SPDX-License-Identifier: GPL-3.0-or-later
#include "../Cart_Reader/SdDbRecord.h"
#include "../Cart_Reader/SdDumpDirectory.h"
#include "../Cart_Reader/SdLogBulk.h"
#include <assert.h>
#include <stdio.h>
#include <string>
#include <algorithm>

struct File {
  std::string data;
  size_t pos = 0, readCalls = 0, readBytes = 0;
  bool badRead = false, badSeek = false, badWrite = false, badSync = false;
  uint64_t curPosition() const { return pos; }
  uint64_t fileSize() const { return data.size(); }
  bool seekSet(uint32_t at) {
    if (badSeek || at > data.size()) return false;
    pos = at;
    return true;
  }
  int read(uint8_t* dest, size_t count) {
    ++readCalls;
    if (badRead) return -1;
    count = std::min(count, data.size() - pos);
    memcpy(dest, data.data() + pos, count);
    pos += count;
    readBytes += count;
    return int(count);
  }
  size_t write(const uint8_t* src, size_t count) {
    if (badWrite) return 0;
    data.append(reinterpret_cast<const char*>(src), count);
    return count;
  }
  bool sync() const { return !badSync; }
};
static std::string record(const std::string& name, const std::string& fields) {
  return name + "\r\n" + fields + "\r\n\r\n";
}
struct Volume {
  bool dedicated = false, enableOk = true, restoreOk = true;
  bool mkdirOk = true, existsOk = false, chdirOk = true;
  unsigned enable = 0, restore = 0, mkdirCalls = 0, chdirCalls = 0;
  bool isDedicatedSpi() const { return dedicated; }
  bool setDedicatedSpi(bool on) {
    if (on) { ++enable; if (!enableOk) return false; }
    else { ++restore; if (!restoreOk) return false; }
    dedicated = on;
    return true;
  }
  bool mkdir(const char*, bool recursive) { assert(recursive); ++mkdirCalls; return mkdirOk; }
  bool exists(const char*) const { return existsOk; }
  bool chdir(const char*) { ++chdirCalls; return chdirOk; }
};
// Model native SdFat's current-directory-relative chdir semantics.
struct LogVolume {
  std::string cwd = "/";
  const std::string dump = "/SNES/ROM/GAME/0";
  bool rootOk = true, dumpOk = true;
  unsigned rootCalls = 0, pathCalls = 0;
  bool chdir() {
    ++rootCalls;
    if (!rootOk) return false;
    cwd = "/";
    return true;
  }
  bool chdir(const char* path) {
    ++pathCalls;
    const std::string target = path[0] == '/' ? path :
        cwd + (cwd == "/" ? "" : "/") + path;
    if (!dumpOk || target != dump) return false;
    cwd = target;
    return true;
  }
};
int main() {
  uint8_t buffer[512];
  unsigned cases = 0;
  // Sweep each possible sector-boundary placement and chunk size; keep
  // first-match semantics when duplicate CRCs exist.
  for (size_t name = 1; name <= 520; ++name) {
    for (size_t chunk : {size_t(1), size_t(7), size_t(512)}) {
      File f;
      const std::string before = record(std::string(name, 'A'), "11111111,ABC");
      f.data = before + record("MATCH", "12345678,DEF") + record("DUP", "12345678");
      assert(seekSdDbRecordFast(f, buffer, chunk, 0, "12345678"));
      assert(f.pos == before.size());
      f.pos = 0;
      assert(seekSdDbRecordFast(f, buffer, chunk, 0, "99999999"));
      assert(f.pos == f.data.size());
      ++cases;
    }
    File f;
    const std::string before = record(std::string(name, 'B'), "11111111,ABCD,11111111,08,032");
    f.data = before + record("TARGET", "22222222,ABCD,87654321,12,048");
    assert(seekSdDbRecordFast(f, buffer, sizeof(buffer), 8, ",ABCD,87654321,"));
    assert(f.pos == before.size());
    ++cases;
  }
  for (const std::string& malformed : {
         std::string("NAME\n12345678\n\n"),
         std::string("NAME\r\n1234\r\n\r\n"),
         std::string("NAME\r\n12345678\r\nnonempty\r\n"),
         std::string("NAME\r\n12345678\r\n"),
         std::string("NAME\rX12345678\r\n\r\n")}) {
    File f; f.data = malformed;
    assert(seekSdDbRecordFast(f, buffer, sizeof(buffer), 0, "99999999") && f.pos == 0);
    ++cases;
  }
  { File f; f.data = record("NAME","12345678;ABCD,87654321,12,048");
    assert(seekSdDbRecordFast(f, buffer, sizeof(buffer), 8, ",ABCD,87654321,") && f.pos == 0);
    ++cases; }
  { File f; f.data = record("NAME","12345678"); f.badRead = true;
    assert(seekSdDbRecordFast(f, buffer, sizeof(buffer), 0, "12345678") && f.pos == 0);
    f.badSeek = true;
    assert(!seekSdDbRecordFast(f, buffer, sizeof(buffer), 0, "12345678"));
    ++cases; }
  // Log scan cache matches a complete rescan after every append, including
  // split headers/CRLF. Copies must contain the full final partial block.
  {
    File log, out;
    SdLogLastHeader cache;
    const std::string data = "OSCR HW3 V15.5\r\n" + std::string(1000, 'X') +
        "\r\nOSCR HW3 V15.5\r\n" + std::string(1537, 'Y') + "\r\n";
    for (size_t length = 1; length <= data.size(); ++length) {
      log.data.push_back(data[length - 1]);
      uint32_t cached = 0, full = 0, scanned = 0;
      assert(sdLogFindStartCached(log, buffer, uint32_t(length), cached, cache, scanned));
      assert(scanned == 1);
      assert(sdLogFindStart(log, buffer, uint32_t(length), full));
      assert(cached == full);
      ++cases;
    }
    uint32_t start = cache.copyStart(), scanned = 0;
    assert(sdLogFindStartCached(log, buffer, uint32_t(log.data.size()), start, cache, scanned));
    assert(scanned == 0);
    assert(sdLogCopy(log, out, buffer, start, uint32_t(log.data.size())));
    assert(out.data == log.data.substr(start));
    out.badWrite = true;
    assert(!sdLogCopy(log, out, buffer, start, uint32_t(log.data.size())));
    log.badRead = true;
    log.data += "x";
    assert(!sdLogFindStartCached(log, buffer, uint32_t(log.data.size()), start, cache, scanned));
    assert(cache.scannedBytes() == 0);
    log.badRead = false;
    log.data = "OSCR HW3 V15.5\r\n";
    assert(sdLogFindStartCached(log, buffer, uint32_t(log.data.size()), start, cache, scanned));
    assert(scanned == log.data.size());
    ++cases;
  }
  // Never leave a temporarily dedicated bus selected, even on errors.
  for (unsigned flags = 0; flags < 128; ++flags) {
    Volume v;
    const bool allow = flags & 1;
    v.dedicated = flags & 2; v.enableOk = flags & 4; v.restoreOk = flags & 8;
    v.mkdirOk = flags & 16; v.existsOk = flags & 32; v.chdirOk = flags & 64;
    const bool original = v.dedicated;
    const bool changed = allow && !original && v.enableOk;
    const bool available = v.mkdirOk || v.existsOk;
    const SdDumpDirStatus expected = changed && !v.restoreOk ? SD_DUMP_DIR_RESTORE_FAILED :
       !available ? SD_DUMP_DIR_MKDIR_FAILED :
       !v.chdirOk ? SD_DUMP_DIR_CHDIR_FAILED : SD_DUMP_DIR_OK;
    assert(sdPrepareDumpDirectory(v, "SNES/ROM/GAME/0", allow) == expected);
    assert(v.enable == unsigned(allow && !original));
    assert(v.restore == unsigned(changed));
    assert(v.mkdirCalls == 1 && v.chdirCalls == unsigned(available));
    if (expected != SD_DUMP_DIR_RESTORE_FAILED) assert(v.dedicated == original);
    ++cases;
  }
  // A matched database record leaves the dump directory selected; a
  // missing record leaves root selected. Both must save the same TXT.
  for (const std::string& initial : {std::string("/"),
          std::string("/SNES/ROM/GAME/0"), std::string("/GB/ROM/OTHER/1")}) {
    for (const char* path : {"SNES/ROM/GAME/0", "/SNES/ROM/GAME/0"}) {
      LogVolume v;
      v.cwd = initial;
      assert(sdLogEnterDirectory(v, path));
      assert(v.cwd == v.dump && v.rootCalls == 1 && v.pathCalls == 1);
      ++cases;
    }
  }
  {
    LogVolume v;
    v.cwd = v.dump;
    // Reproduce the reported failure with the old code.
    assert(!v.chdir("SNES/ROM/GAME/0"));
    v.pathCalls = 0;
    v.rootOk = false;
    assert(!sdLogEnterDirectory(v, "SNES/ROM/GAME/0"));
    assert(v.rootCalls == 1 && v.pathCalls == 0);
    v.rootOk = true;
    v.dumpOk = false;
    assert(!sdLogEnterDirectory(v, "SNES/ROM/GAME/0"));
    assert(v.cwd == "/" && v.pathCalls == 1);
    assert(!sdLogEnterDirectory(v, ""));
    assert(!sdLogEnterDirectory(v, nullptr));
    ++cases;
  }
  printf("%u standalone SD completion/setup cases passed\n", cases);
}
