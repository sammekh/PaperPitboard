#pragma once

#include <stdint.h>

// The e-ink panel. Everything board-specific stays behind the Hal classes: the
// rest of the firmware only sees sizes, keys, a clock and a battery.
class HalDisplay {
 public:
  bool begin();
  uint8_t* frameBuffer() const;
  int panelWidth() const;  // landscape, pixels
  int panelHeight() const;
  // full: clears away ghosting, but flashes. Blocks until the picture stands (0.5 to 1 s).
  void show(bool full);
  void sleep();
};

extern HalDisplay display;
