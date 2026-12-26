#pragma once

#include "activities/Activity.h"
#include "components/Grid.h"

// The races to replay: the season on top, to be changed in a list that folds out,
// and its races below, loaded when the season is picked.
class RaceListActivity : public Activity {
 public:
  const char* name() const override { return "RaceList"; }
  void onEnter() override;
  void onResume() override;
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;
  bool preventAutoSleep() const override;

 private:
  enum class Focus : uint8_t { Season, SeasonList, Races };

  static int newest();  // the last season with a race run
  static int seasons();
  void onListKey(Key k);
  void moveInRaces(Key k);
  void drawSeason(Gfx& g) const;
  void drawSeasonList(Gfx& g) const;
  void drawRaces(Gfx& g);

  int year = 0;
  int pickedSeason = 0;  // in the open list, 0 = the newest
  Focus focus = Focus::Season;
  Grid grid;
};
