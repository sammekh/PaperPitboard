#pragma once

#include "activities/Activity.h"

// Shown once after a crash: what happened, for a bug report.
class CrashActivity : public Activity {
 public:
  const char* name() const override { return "Crash"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;
};
