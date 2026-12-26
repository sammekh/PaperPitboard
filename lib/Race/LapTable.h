#pragma once

#include <stdint.h>

#include "Race.h"

// Lap times while a race loads: one row per driver, 0 = missing.
class LapTable {
 public:
  // starts: room for when each lap began, which only OpenF1 tells.
  bool begin(int drivers, bool starts);
  void dropStarts() { startOf.reset(); }

  void setTime(int driver, int lap, uint32_t ms);   // lap from 0
  void setStart(int driver, int lap, uint32_t ms);  // since a time before the race, never 0
  uint32_t& time(int d, int k) { return timeOf[d * MAX_LAPS + k]; }
  uint32_t time(int d, int k) const { return timeOf[d * MAX_LAPS + k]; }
  uint32_t start(int d, int k) const { return startOf ? startOf[d * MAX_LAPS + k] : 0; }

  // OpenF1 has gaps: a car starting from the pit lane has no time for lap 1, and
  // now and then laps are missing. A gap gets the time up to the next lap start
  // that is known, shared evenly. raceStart is for cars whose first start is unknown.
  void fillGaps(uint32_t raceStart);

  uint32_t firstStart() const;  // the first car to begin lap 1, 0 = unknown

  int drivers = 0;
  uint8_t seen[MAX_DRIVERS] = {};  // laps with any data
  uint8_t laps[MAX_DRIVERS] = {};  // laps completed, known once the gaps are filled

 private:
  Buffer<uint32_t> timeOf, startOf;
};

// Before 2023 nothing says when a race was stopped, but it shows: no car crosses
// the line for many minutes, and all have one endless lap. Such a pause is cut to
// three minutes, the same for every car, and noted in stops. real: safety cars
// and flags known from elsewhere, moved along with the cut.
struct Stop {
  uint32_t from, to;
};
constexpr int MAX_STOPS = 6;
int shortenStops(LapTable& t, Stop (&stops)[MAX_STOPS], RaceEvent* real, int reals);
