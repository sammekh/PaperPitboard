#pragma once

#include <Problem.h>
#include <stdint.h>

#include "activities/Activity.h"

// Tries a Wi-Fi network: asks for the password if needed, says how it went, and
// saves the network if it works.
class JoinActivity : public Activity {
 public:
  enum class Password : uint8_t { None, Saved, Ask };

  JoinActivity(const char* network, Password from);

  const char* name() const override { return "Join"; }
  void onEnter() override;
  void onResume() override;
  void onKey(Key k) override;
  bool tick(uint32_t nowMs) override;
  void draw(Gfx& g) override;
  bool preventAutoSleep() const override { return step == Step::Joining; }

 private:
  enum class Step : uint8_t { Asking, Joining, Failed, Joined };

  void ask();
  void join(const char* password);

  char network[33];
  Password from;
  Step step = Step::Asking;
  bool typed = false;  // the keyboard closed with a password
  Problem problem = Problem::None;
};
