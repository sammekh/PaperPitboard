#pragma once

#include "activities/Activity.h"

// One race weekend: the circuit and the start of every session.
class WeekendActivity : public Activity {
 public:
  explicit WeekendActivity(int round) : round(round) {}

  const char* name() const override { return "Weekend"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  int round;
};
