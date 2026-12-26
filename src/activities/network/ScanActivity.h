#pragma once

#include "activities/Activity.h"
#include "components/Ui.h"
#include "network/NetTask.h"

// The Wi-Fi networks in range, to add one.
class ScanActivity : public Activity {
 public:
  const char* name() const override { return "Scan"; }
  void onEnter() override;
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;
  bool preventAutoSleep() const override { return searching; }

 private:
  void choose(int i);

  NetTask::Found nets[NetTask::MAX_FOUND] = {};
  int count = 0;
  bool searching = false;
  ui::List list;
};
