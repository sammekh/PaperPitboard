#pragma once

#include <Playback.h>

#include "activities/Activity.h"

// The position of every driver after every lap, one of them bold.
class LapChartActivity : public Activity {
 public:
  explicit LapChartActivity(Playback& playback) : playback(playback) {}

  const char* name() const override { return "LapChart"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  Playback& playback;
};
