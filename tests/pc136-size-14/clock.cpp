// Differential test against the unmodified Etherkit implementation.
#include <cstdio>
#include <cstdlib>
#include <type_traits>
#include "ReaderClock.h"
WireTrace Wire;
#ifdef EXPECT_FULL
static_assert(std::is_same<ReaderClock, Si5351>::value, "full driver required");
#else
static_assert(!std::is_same<ReaderClock, Si5351>::value, "preset driver inactive");
template<class Driver>
static void pairPll(Driver& device) {
  device.set_pll(SI5351_PLL_FIXED, SI5351_PLLA);
  device.set_pll(SI5351_PLL_FIXED, SI5351_PLLB);
}
template<class Driver>
static std::vector<unsigned> scenario(unsigned seed, unsigned drop) {
  // Match zero-initialization of the actual sketch's global object.
  static Driver device;
  Wire = WireTrace{};
  for (unsigned i = 0; i < 256; ++i) Wire.regs[i] = seed + i * 47;
  Wire.regs[0] &= 127;
  Wire.absent = true;
  assert(!device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  Wire.absent = false;
  Wire.busy = seed % 4;
  Wire.drop = drop;
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  // SNES unlock -> standard clocks. A disabled output must stay disabled
  // when the same channel is retuned.
  device.set_freq(100000000ULL, SI5351_CLK1);
  device.set_freq(100000000ULL, SI5351_CLK2);
  device.set_freq(400000000ULL, SI5351_CLK0);
  device.output_enable(SI5351_CLK1, 0);
  device.output_enable(SI5351_CLK2, 1);
  device.output_enable(SI5351_CLK0, 1);
  device.update_status();
  device.set_freq(2147727200ULL, SI5351_CLK0);
  device.set_freq(357954500ULL, SI5351_CLK1);
  device.set_freq(307200000ULL, SI5351_CLK2);
  Wire.absent = true;
  assert(!device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  Wire.absent = false;
  device.set_freq(100000000ULL, SI5351_CLK1);
  // N64, SFM, SV/GPC, self test and remaining optional cores.
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  device.set_freq(200000000ULL, SI5351_CLK1);
  device.output_enable(SI5351_CLK1, 1);
  device.update_status();
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  pairPll(device);
  device.set_freq(2147727200ULL, SI5351_CLK0);
  device.output_enable(SI5351_CLK1, 0);
  device.output_enable(SI5351_CLK2, 0);
  device.output_enable(SI5351_CLK0, 1);
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  pairPll(device);
  device.set_freq(2147727200ULL, SI5351_CLK0);
  device.set_freq(307200000ULL, SI5351_CLK2);
  device.output_enable(SI5351_CLK0, 1);
  device.output_enable(SI5351_CLK1, 0);
  device.output_enable(SI5351_CLK2, 1);
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  pairPll(device);
  device.set_freq(400000000ULL, SI5351_CLK0);
  device.set_freq(100000000ULL, SI5351_CLK1);
  device.set_freq(307200000ULL, SI5351_CLK2);
  device.output_enable(SI5351_CLK1, 1);
  device.output_enable(SI5351_CLK2, 1);
  device.output_enable(SI5351_CLK0, 1);
  assert(device.init(SI5351_CRYSTAL_LOAD_8PF, 0, 0));
  device.set_freq(1073863500ULL, SI5351_CLK1);
  device.set_freq(357954500ULL, SI5351_CLK2);
  device.set_freq(5369317500ULL, SI5351_CLK0);
  device.update_status();
  return Wire.events;
}

int main() {
  unsigned total = 0;
  for (unsigned i = 0; i < 256; ++i) {
    auto expected = scenario<Si5351>(i, i);
    auto actual = scenario<ReaderClock>(i, i);
    if (expected != actual) {
      unsigned j = 0;
      while (j < expected.size() && j < actual.size() && expected[j] == actual[j]) ++j;
      std::fprintf(stderr, "Wire mismatch, seed %u event %u (expected %d, got %d)\n",
                   i, j, j < expected.size() ? int(expected[j]) : -1, j < actual.size() ? int(actual[j]) : -1);
      return 1;
    }
    total += expected.size();
  }
  std::printf("PASS: 256 Si5351 sequences, %u Wire events\n", total);
}
#endif
