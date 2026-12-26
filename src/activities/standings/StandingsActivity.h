#pragma once

#include "activities/Activity.h"

// The championship: drivers and teams.
class StandingsActivity : public Activity {
 public:
  const char* name() const override { return "Standings"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  bool teams = false;
  int page = 0, pages = 1;
};
