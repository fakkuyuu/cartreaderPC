// Test the shipping wrappers with the same two overloads and an instrumented clock.
#include <cassert>
#include <vector>
#include <cstdint>

struct __FlashStringHelper { int id; };
static std::vector<int> events;
void delay(unsigned long ms) { events.push_back(int(ms)); }
void println_Msg(const __FlashStringHelper* p) { events.push_back(p->id); }
void print_Msg(const __FlashStringHelper* p) { events.push_back(-p->id); }
void display_Update() { events.push_back(0); }
#include "CompactUi.h"

template<unsigned Ms>
static void checkDelay() {
  events.clear();
  fixedDelayMs<Ms>();
  assert(events == std::vector<int>({Ms}));
}

int main() {
  checkDelay<10>();
  checkDelay<20>();
  checkDelay<50>();
  checkDelay<100>();
  checkDelay<200>();
  checkDelay<300>();
  checkDelay<400>();
  checkDelay<500>();
  checkDelay<1000>();
  checkDelay<3000>();
  const __FlashStringHelper labels[]={{1},{2}};
  for (auto& label: labels) {
    events.clear();
    printLineAndRefresh(&label);
    printAndRefresh(&label);
    assert(events == std::vector<int>({label.id,0,-label.id,0}));
  }
}
