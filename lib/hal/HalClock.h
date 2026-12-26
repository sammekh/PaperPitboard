#pragma once

#include <time.h>

// The clock chip keeps UTC while the device sleeps; the system time is set from
// it at start-up, and it from the internet at every sync.
class HalClock {
 public:
  void begin();
  static time_t now();    // UTC; 0: never set
  void saveSystemTime();  // after an internet time sync

 private:
  bool found = false;
};

extern HalClock halClock;
