#pragma once

// Keep each repeated unsigned-long argument setup in one place. Preserve
// Arduino's delay(), including its normal interrupt and yield behaviour.
template<unsigned Milliseconds>
static void __attribute__((noinline, noclone)) fixedDelayMs() {
  delay(Milliseconds);
}

void println_Msg(const __FlashStringHelper*);
void print_Msg(const __FlashStringHelper*);
void display_Update();

// Keep the two output paths separate: only println_Msg advances the cursor
// and filters prompts from the log. Both must still flush after printing.
static void __attribute__((noinline, noclone)) printLineAndRefresh(const __FlashStringHelper* message) {
  println_Msg(message);
  display_Update();
}

static void __attribute__((noinline, noclone)) printAndRefresh(const __FlashStringHelper* message) {
  print_Msg(message);
  display_Update();
}
