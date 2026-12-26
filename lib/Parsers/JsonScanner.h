#pragma once

#include <stdint.h>

#include "ByteSink.h"

// Scans JSON and hands on every string value with its key. Enough for
// Jolpica-F1, which sends numbers as strings too.
class JsonScanner : public ByteSink {
 public:
  void restart() override;
  void feed(const char* data, size_t n) override;
  bool finish() override { return done; }

 protected:
  virtual void onValue(const char* key, const char* value) = 0;
  virtual void onObjectStart(const char* /*key*/) {}
  virtual void onObjectEnd() {}
  virtual void onRestart() {}

 private:
  void put(char c);
  void putCodePoint(int cp);

  char key[24] = "";
  char str[64];
  int len = 0, depth = 0, unicode = 0, unicodeDigits = 0;
  bool inString = false, escaped = false, haveValue = false, done = false;
};
