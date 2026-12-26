#pragma once

#include <stdint.h>

enum class Key : uint8_t { Back, Confirm, Left, Right, Up, Down, Power, None = 255 };

// The keys. A small task samples them, so a press during a screen refresh (half
// a second and more) is not lost.
class HalInput {
 public:
  void begin();           // before start(): isHeldNow() works
  bool isHeldNow(Key k);  // reads the key at once; only before start()
  void start();
  void press(Key k);  // as if it had been pressed
  Key next();         // the next press waiting, Key::None if there is none
  void flush();       // forget waiting presses
  bool held(Key k) const;
  uint32_t lastPressMs() const { return lastPress; }

 private:
  static void task(void* self);
  void* queue = nullptr;
  volatile uint8_t heldKeys = 0;
  volatile uint32_t lastPress = 0;
};

extern HalInput input;
