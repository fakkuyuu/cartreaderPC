#include "InitialDbScanP52.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
struct File {
  std::string data;
  size_t pos = 0, readCalls = 0, seekCalls = 0;
  size_t failReadAt = size_t(-1);
  bool failSeekOnce = false;
  explicit File(std::string s) : data(std::move(s)) {}
  uint32_t curPosition() const { return pos; }
  int read(uint8_t* b, size_t n) {
    ++readCalls;
    if (pos >= failReadAt) return -1;
    n = std::min(n, data.size() - pos);
    memcpy(b, data.data() + pos, n);
    pos += n;
    return int(n);
  }
  bool seekSet(uint32_t p) {
    ++seekCalls;
    if (failSeekOnce) { failSeekOnce = false; return false; }
    if (p > data.size()) return false;
    pos = p;
    return true;
  }
};
static std::string rec(std::string title, std::string data) {
  return title + "\r\n" + data + "\r\n\r\n";
}
static const std::string s0 = "12345678,1234,ABCD1234,32,128";
static const std::string s1 = "87654321,1234,11112222,24,096";
static const std::string g0 = "12345678,ABCD,08,FLASH512_V123";
static const std::string g1 = "12345678,EFGH,16,EEPROM_V123";
static const std::string n0 = "12345678,aabbccdd,4e45531a000000000000000000000000";
static const std::string n1 = "12345678,11223344,4E45531A000000000000000000000000";
static const std::string nf = "12345678,BD7BC39F,4E45531A000000000000000000000000";
int main() {
  uint8_t buf[512];
  unsigned cases = 0;
  auto check = [&](std::string db, InitialDbModeP52 mode, const char* a,
                   const char* b, size_t expected, size_t cap = 512) {
    File f(db);
    seekInitialDbP52(f, buf, cap, mode, a, b);
    assert(f.pos == expected);
    ++cases;
  };
  // Vary title lengths and chunks so both CRLF and key cross boundaries.
  for (size_t cap : {size_t(1), size_t(7), size_t(31), size_t(320), size_t(512)}) {
    for (size_t len = 1; len <= 530; ++len) {
      const std::string prefix = rec(std::string(len, 'X'), s0);
      const std::string target = rec("target", s1);
      check(prefix + target + target, P52_SNES, "1234", "11112222", prefix.size(), cap);
      check(prefix + target, P52_SNES, "9999", "11112222", (prefix + target).size(), cap);
      const std::string ga = rec(std::string(len, 'G'), g0), gb = rec("target", g1);
      check(ga + gb + gb, P52_GBA, "EFGH", nullptr, ga.size(), cap);
      check(ga + gb, P52_GBA, "NONE", nullptr, (ga + gb).size(), cap);
      const std::string na = rec(std::string(len, 'N'), nf), nb = rec("match", n0), nc = rec("other", n1);
      check(na + nb + nc, P52_NES, "11223344", "AABBCCDD", na.size(), cap);
      check(na + nb + nc, P52_NES, "FFFFFFFF", nullptr, na.size() + nb.size(), cap);
    }
  }
  check(rec("A", s0) + rec("B", s1), P52_SNES, "1234", "ABCD1234", 0);
  check("broken\n" + rec("target", g1), P52_GBA, "EFGH", nullptr, 0);
  check(rec("bad", "12345678,1234,ABCD1234,32,128X") + rec("target", s1), P52_SNES, "1234", "11112222", 0);
  check(rec("bad", "12345678,0x001234,4E45531A000000000000000000000000") + rec("target", n1), P52_NES, "11223344", nullptr, 0);
  check(rec("bad", g0).substr(0, rec("bad", g0).size() - 1), P52_GBA, "ABCD", nullptr, 0);
  check("", P52_NES, "AABBCCDD", nullptr, 0);
  check(rec("A", n0), P52_NES, "AABBCCDD", nullptr, 0);
  check(rec("A", s0), P52_SNES, "1234", "abcd1234", rec("A", s0).size());
  File fail(rec(std::string(700, 'X'), g0) + rec("target", g1));
  fail.failReadAt = 512;
  seekInitialDbP52(fail, buf, 512, P52_GBA, "EFGH", nullptr);
  assert(fail.pos == 0); ++cases;
  File failSeek(rec("first", g0) + rec("target", g1));
  failSeek.failSeekOnce = true;
  seekInitialDbP52(failSeek, buf, 512, P52_GBA, "EFGH", nullptr);
  assert(failSeek.pos == 0); ++cases;
  // GBA retains the 192-byte ROM header already held in sdBuffer.
  memset(buf, 0xA5, 192);
  File preserve(rec(std::string(700, 'G'), g0) + rec("target", g1));
  seekInitialDbP52(preserve, buf + 192, sizeof(buf) - 192, P52_GBA, "EFGH", nullptr);
  assert(preserve.pos == rec(std::string(700, 'G'), g0).size());
  for (size_t i = 0; i < 192; ++i) assert(buf[i] == 0xA5);
  ++cases;
  std::cout << cases << " parser-position cases passed\n";
}
