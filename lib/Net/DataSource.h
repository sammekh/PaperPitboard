#pragma once

#include <ByteSink.h>

#include "Problem.h"

// One of the data services. On the device an HTTPS connection (src/network/HttpSource),
// in the tests a folder of files.
class DataSource {
 public:
  virtual ~DataSource() = default;
  // Fetches path and feeds the answer to sink. Repeats by itself after a short
  // failure, or when the service asks for a pause.
  virtual Problem get(const char* path, ByteSink& sink) = 0;
};

// Told what a fetch is doing; can stop it.
class Progress {
 public:
  virtual ~Progress() = default;
  virtual void say(const char* text) = 0;         // "Loading lap times (3 of 11)"
  virtual void pause(int /*seconds*/) {}          // the service is busy: going on after this; 0 = going on now
  virtual bool stopped() const { return false; }  // true: give up, something else was asked for
};
