#pragma once

#include <stdint.h>

class HalPower {
 public:
  void begin();   // first of all at start-up: frees pads held through deep sleep, quiets the SD card
  int battery();  // percent, -1 = unknown

  enum class Wake : uint8_t { Start, PowerKey, Timer };
  Wake wakeReason() const { return wake; }

  // Slows the processor down while nothing happens. The USB port needs full speed,
  // so it stays fast while a computer is connected.
  void saving(bool on);

  // Doesn't return: the power key (or the timer, 0 = none) starts the device anew.
  [[noreturn]] void deepSleep(uint32_t wakeAfterS);

 private:
  Wake wake = Wake::Start;
  bool slow = false;
};

extern HalPower power;
