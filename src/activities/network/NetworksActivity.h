#pragma once

#include "activities/Activity.h"
#include "components/Ui.h"

// The saved Wi-Fi networks: add one, or forget one.
class NetworksActivity : public Activity {
 public:
  const char* name() const override { return "Networks"; }
  void onKey(Key k) override;
  void draw(Gfx& g) override;

 private:
  ui::List list;
  bool asking = false;  // "Forget it?"
  char text[33] = "";
};
