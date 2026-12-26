#pragma once

#include "Settings.h"
#include "activities/Activity.h"
#include "components/Ui.h"

// The settings in four tabs, drawn from the table in Settings.cpp.
class SettingsActivity : public Activity {
 public:
  const char* name() const override { return "Settings"; }
  void onEnter() override { showTab(0); }
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;

 private:
  void showTab(int d);  // the next (1) or last (-1)
  void choose(const SettingInfo& s);
  const char* value(const SettingInfo& s);
  void drawTabs(Gfx& g, int top) const;
  void drawNetworkState(Gfx& g, int top) const;

  int tab = 0;
  const SettingInfo* rows[8] = {};  // of this tab
  ui::List list;
  char text[48] = "";
  uint32_t seen = 0;  // NetTask's changes
};
