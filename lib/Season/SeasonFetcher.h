#pragma once

#include <DataSource.h>

#include "Season.h"

// Gets the season to show from the internet, and moves on to the next one by
// itself when the last race is over and the new calendar is out.
class SeasonFetcher {
 public:
  SeasonFetcher(DataSource& openF1, DataSource& jolpica) : openF1(openF1), jolpica(jolpica) {}

  // have: the season shown until now. now: 0 if the clock isn't set.
  Problem fetchSeason(const Season& have, time_t now, Season& out);

  // Those of the season once it has begun, else the final ones of the year before.
  Problem fetchStandings(const Season& season, time_t now, bool teams, Standings& out);

 private:
  Problem calendar(int year, const Season& have, Season& out);
  Problem standings(int year, bool teams, Standings& out);

  DataSource& openF1;
  DataSource& jolpica;
};
