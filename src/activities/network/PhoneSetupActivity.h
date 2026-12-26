#pragma once

#include "activities/Activity.h"
#include "network/NetTask.h"

// The phone setup: a QR code for the device's own network, then a page on the phone.
class PhoneSetupActivity : public Activity {
 public:
  const char* name() const override { return "PhoneSetup"; }
  void onEnter() override { netTask.startSetup(); }
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;
  bool preventAutoSleep() const override { return true; }  // it closes itself after 10 minutes

 private:
  static int qrCode(Gfx& g, int top, int size, const char* text);

  uint32_t seen = 0;
};
