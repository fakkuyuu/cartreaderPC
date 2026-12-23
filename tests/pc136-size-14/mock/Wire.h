#pragma once
#include <stdint.h>
#include <cassert>
#include <vector>

// Record address phases, transactions and returned bytes separately. Emulate
// a register pointer with sequential writes and optional failed reads.
struct WireTrace {
  uint8_t regs[256], index = 0, reply = 0;
  unsigned busy = 0, drop = 0, reads = 0;
  bool absent = false, ready = false;
  std::vector<unsigned> events;
  std::vector<uint8_t> tx;

  void begin() { events.push_back(0x100); }
  void beginTransmission(uint8_t addr) {
    events.push_back(0x200 + addr);
    tx.clear();
  }
  void write(uint8_t b) {
    events.push_back(b);
    tx.push_back(b);
  }
  uint8_t endTransmission() {
    events.push_back(absent ? 0x302 : 0x300);
    if (absent) return 2;
    if (!tx.empty()) {
      index = tx[0];
      for (unsigned i = 1; i < tx.size(); ++i) regs[index++] = tx[i];
    }
    return 0;
  }
  uint8_t requestFrom(uint8_t addr, uint8_t n) {
    assert(n == 1);
    events.push_back(0x400 + addr);
    ready = (++reads != drop);
    reply = regs[index];
    if (index == 0 && busy) {
      --busy;
      reply |= 128;
    }
    return ready;
  }
  bool available() { return ready; }
  uint8_t read() {
    assert(ready);
    ready = false;
    events.push_back(0x500 + reply);
    return reply;
  }
};
extern WireTrace Wire;
