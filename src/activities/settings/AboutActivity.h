#pragma once

#include "activities/Activity.h"

// Version, notice and data sources.
class AboutActivity : public Activity {
 public:
  const char* name() const override { return "About"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;
};
