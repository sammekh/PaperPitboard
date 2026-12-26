#pragma once

#include <stdint.h>

#include "ByteSink.h"

// Reads CSV with a header line. Only the wanted columns are handed on, found by
// their names, so a service may add or reorder columns.
class CsvReader : public ByteSink {
 public:
  static constexpr int MAX_COLUMNS = 8;

  // columns: a static array of n names.
  CsvReader(const char* const* columns, int n);

  void restart() override;
  void feed(const char* data, size_t n) override;
  bool finish() override;

  int rows() const { return rowCount; }

 protected:
  // v[i] is the value of columns[i], "" if absent.
  virtual void onRow(const char* const* v) = 0;
  virtual void onRestart() {}

 private:
  static constexpr int MAX_FIELDS = 32;
  static constexpr int LINE = 640;

  void endField();
  void endRow();

  const char* const* want;
  int wanted;
  int8_t column[MAX_COLUMNS] = {};
  bool headerDone = false, quoted = false;
  char line[LINE];
  int len = 0, fieldStart = 0, fields = 0;
  uint16_t field[MAX_FIELDS];
  int rowCount = 0;
};
