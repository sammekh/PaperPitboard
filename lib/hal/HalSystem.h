#pragma once

#include <stdint.h>

// Crashes, and the other firmware on the device.
namespace HalSystem {

void begin();     // early at start-up
void beginLog();  // the log on the USB port, only in development builds

// The last start ended in a crash. Its facts, for the crash screen.
struct Crash {
  bool happened;
  const char* reason;  // "Load access fault", an assert's text, "watchdog"
  const char* screen;  // the screen it happened on
  uint32_t pc, ra;     // where in the program; decode with riscv32-esp-elf-addr2line
  int inARow;          // crashes without a good minute in between
};
const Crash& crash();
void noteScreen(const char* name);  // for the next crash report
void runningWell();                 // after a minute without trouble: the count starts anew

// The device has room for two firmwares. True if the other one was found and
// chosen: a restart then starts it.
bool switchToOther();
[[noreturn]] void restart();

uint32_t freeHeap();
uint32_t lowestHeap();  // since the start
uint32_t random();
void chipId(uint8_t (&id)[6]);

const char* version();

}  // namespace HalSystem
