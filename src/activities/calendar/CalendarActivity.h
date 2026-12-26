#pragma once

#include "activities/Activity.h"
#include "components/Grid.h"

// All rounds of the season.
class CalendarActivity : public Activity {
 public:
  explicit CalendarActivity(int round) { grid.picked = round; }

  const char* name() const override { return "Calendar"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  Grid grid;
};
