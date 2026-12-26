#pragma once

#include <Gfx.h>
#include <HalInput.h>
#include <stdint.h>

#include <memory>
#include <vector>

// One screen. The main loop hands it keys and time, and draws it when it asks for that.
class Activity {
 public:
  virtual ~Activity() = default;

  virtual const char* name() const = 0;  // at most 15 letters, for the log and crash reports

  virtual void onEnter() {}   // opened
  virtual void onResume() {}  // on top again, after the screen above it closed

  // A key was pressed. The screen is drawn again after every key.
  virtual void onKey(Key k) = 0;

  // Called about 30 times a second. True: something changed, draw again.
  virtual bool tick(uint32_t /*nowMs*/) { return false; }

  // The whole screen, on white.
  virtual void draw(Gfx& g) = 0;

  virtual bool preventAutoSleep() const { return false; }

  // True while the picture moves: fewer full refreshes, as they flash.
  virtual bool moving() const { return false; }
};

// The open screens: the one on top is shown, Back returns to the one below. All
// changes take effect after the key or tick that asked for them.
class ActivityManager {
 public:
  void open(std::unique_ptr<Activity> a);     // on top of this one
  void replace(std::unique_ptr<Activity> a);  // in its place: Back skips it
  void back(int screens = 1);
  void backTo(const char* name);  // closes everything above that screen
  void home();                    // closes all but the first

  Activity& top() { return *stack.back(); }
  bool empty() const { return stack.empty(); }
  bool apply();  // for the main loop: true if another screen is on top now

 private:
  std::vector<std::unique_ptr<Activity>> stack;
  std::unique_ptr<Activity> next;
  int close = 0;
};

extern ActivityManager activities;

template <class T, class... Args>
void openActivity(Args&&... args) {
  activities.open(std::make_unique<T>(std::forward<Args>(args)...));
}
template <class T, class... Args>
void replaceActivity(Args&&... args) {
  activities.replace(std::make_unique<T>(std::forward<Args>(args)...));
}
