#pragma once

#include <Playback.h>

#include "activities/Activity.h"

// A race played back: the cars on the track, the running order and flags.
class ReplayActivity : public Activity {
 public:
  explicit ReplayActivity(int index) : index(index) {}

  const char* name() const override { return "Replay"; }
  void onEnter() override;
  void onResume() override { lastFrame = 0; }
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;
  bool preventAutoSleep() const override { return loading() || moving(); }
  bool moving() const override { return playback.race() && !playback.paused; }

 private:
  static bool loading();
  void start();
  void drawWaiting(Gfx& g) const;
  void drawHead(Gfx& g, const Car& leader) const;
  void drawTrack(Gfx& g, const Car* cars, int n, int top, int height) const;
  void drawTower(Gfx& g, const Car* cars, int n, int top) const;

  int index;  // in the season's list
  Playback playback;
  uint32_t lastFrame = 0;
};
