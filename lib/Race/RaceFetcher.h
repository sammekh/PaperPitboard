#pragma once

#include <DataSource.h>

#include "Race.h"

constexpr int MAX_RACES = 30;  // in a season

struct RaceList {
  uint16_t year = 0;
  uint8_t count = 0;
  RaceEntry race[MAX_RACES];
};

// Loads the races run in a season, and single races, from the two services.
class RaceFetcher {
 public:
  RaceFetcher(DataSource& openF1, DataSource& jolpica, Progress& progress)
      : openF1(openF1), jolpica(jolpica), progress(progress) {}

  // now: races that haven't ended are left out (0: clock not set, all are listed).
  Problem fetchList(int year, int64_t now, RaceList& out);
  Problem fetchRace(const RaceEntry& entry, Race& out);

 private:
  DataSource& openF1;
  DataSource& jolpica;
  Progress& progress;
};
