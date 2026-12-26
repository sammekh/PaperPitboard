#pragma once

#include <Playback.h>

#include "activities/Activity.h"

// Every driver's stints: with the tyres from 2023 on, before that only the stops.
class TyresActivity : public Activity {
 public:
  explicit TyresActivity(Playback& playback) : playback(playback) {}

  // What it is called for this race; "" if nothing is known.
  static const char* title(const Race& r) { return r.tyresKnown ? "Tyres" : r.stopsKnown ? "Pit stops" : ""; }

  const char* name() const override { return "Tyres"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  Playback& playback;
};
