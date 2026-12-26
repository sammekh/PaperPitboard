#pragma once

#include "activities/Activity.h"

// The next race and the countdown to it.
class HomeActivity : public Activity {
 public:
  const char* name() const override { return "Home"; }
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;

 private:
  void countdown(Gfx& g, int top, long secondsLeft);
  void seasonOver(Gfx& g);

  long shownMinute = 0;
};
