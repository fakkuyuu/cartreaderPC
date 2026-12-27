// SPDX-License-Identifier: GPL-3.0-or-later
#include "ReaderBus.h"
WireTrace Wire;
int main() {
  readerBus.begin();
  Wire.absent = true;
  readerBus.beginTransmission(0x60);
  assert(readerBus.endTransmission() == 2);
  Wire.absent = false;
  rejectData = true;
  readerBus.beginTransmission(0x60);
  readerBus.write(1);
  readerBus.write(2);
  assert(readerBus.endTransmission() == 3 && Wire.tx.size() == 1);
  rejectData = false;
  loseBus = true;
  readerBus.beginTransmission(0x60);
  assert(readerBus.endTransmission() == 4);
  assert(readerBus.readRegByte(0x60) == 0);
  assert(TWCR.stops == 2 && TWCR.releases == 2);
  loseBus = false;
  Wire.drop = 1;
  Wire.regs[Wire.index] = 0x55;
  assert(readerBus.readRegByte(0x60) == 0);
  assert(readerBus.readRegByte(0x60) == 0x55);
  assert(TWCR.stops == 4 && TWCR.state == Control::Idle && TWCR.waits == 0);
}
