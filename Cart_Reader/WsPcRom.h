// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>
#include <string.h>

// Header-decoded WS ROMs occupy the highest 64 KiB mapper banks. Keep
// file offsets independent of the currently selected bank for retries.
static inline bool wsPcRomSizeSupported(uint32_t size) {
  return size >= 262144UL && size <= 16777216UL && !(size & 65535UL);
}

static inline uint8_t wsPcRomBankForOffset(uint32_t size, uint32_t offset) {
  return uint8_t(256UL - (size >> 16) + (offset >> 16));
}

// The WS retry profile accepts only 512-byte frames and at most a 64 KiB
// window. A retransmission replaces that frame's sum; even changed source
// reads cannot add the same bytes twice. Storage is borrowed from sdBuffer
// only while the raw PC transport is active. Byte access avoids alignment
// and aliasing assumptions about the sector buffer.
class WsPcRomChecksum {
 public:
  enum { slots = 128, storageBytes = slots * 2 };

  void reset(uint8_t* storage) {
    storage_ = storage;
    total_ = 0;
    pending_ = false;
  }

  void roundStarted(uint8_t round) {
    finish();
    // Round zero means a new window, not the first attempt at this frame.
    // Keep prior windows in total_, and keep this window's slots on retry.
    if (!round) memset(storage_, 0, storageBytes);
  }

  void begin(uint32_t offset, uint32_t size, bool witch) {
    finish();
    slot_ = uint8_t(offset >> 9) & (slots - 1);
    included_ = !witch || wsPcRomBankForOffset(size, offset) >= 0xfe;
    final_ = offset == size - 512UL;
    block_ = 0;
    pending_ = true;
  }

  void addWord(uint8_t low, uint8_t high) {
    lastWord_ = uint16_t(low) + high;
    block_ += lastWord_;
  }

  void finish() {
    if (!pending_) return;
    uint16_t sum = included_ ? block_ : 0;
    // Read all bytes for transport CRCs; exclude the actual stored checksum
    // from only the WS internal sum, including when the last frame retries.
    if (included_ && final_) sum -= lastWord_;
    uint8_t* const slot = storage_ + uint16_t(slot_) * 2;
    const uint16_t old = uint16_t(slot[0]) | (uint16_t(slot[1]) << 8);
    total_ = uint16_t(total_ - old + sum);
    slot[0] = uint8_t(sum);
    slot[1] = uint8_t(sum >> 8);
    pending_ = false;
  }

  uint16_t value() const { return total_; }

 private:
  uint8_t* storage_;
  uint16_t total_, block_, lastWord_;
  uint8_t slot_;
  bool pending_, included_, final_;
};
