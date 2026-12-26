#pragma once

#include <stddef.h>

// Takes an answer from the internet piece by piece as it arrives, so even a
// 300 KB answer never has to fit in memory.
class ByteSink {
 public:
  virtual ~ByteSink() = default;
  virtual void restart() = 0;  // the request is sent (again): forget what came so far
  virtual void feed(const char* data, size_t n) = 0;
  virtual bool finish() = 0;  // the answer has ended: false if it was cut off
};
