#pragma once

#include "activities/Activity.h"
#include "components/Ui.h"

// Pick a time zone: first the region, then the city.
class TimeZoneActivity : public Activity {
 public:
  // region: "Europe"; nullptr for the list of regions.
  explicit TimeZoneActivity(const char* region = nullptr) : region(region) {}

  const char* name() const override { return region ? "TimeZoneCity" : "TimeZone"; }
  void onEnter() override;
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  static constexpr int MAX_ROWS = 160;

  const char* label(int i);  // "New York"

  const char* region;
  uint16_t zone[MAX_ROWS];  // the rows, as places in TIME_ZONES (of a region: its first zone)
  ui::List list;
  char text[40] = "";
};
