#pragma once

#include <CsvReader.h>

#include "Race.h"

// Turns OpenF1's race control messages into safety car, virtual safety car, red
// and yellow flag periods.
class FlagTimeline : public CsvReader {
 public:
  // t0: the start of the race, ms since 1970. lines: when the winner ended each lap.
  FlagTimeline(int64_t t0, const uint32_t* lines, int laps);

  void close();  // the race is over: end what is still open, and add the yellow flags

  static constexpr int MAX_EVENTS = 60;
  RaceEvent event[MAX_EVENTS];
  int events = 0;

 protected:
  void onRow(const char* const* v) override;
  void onRestart() override { clear(); }

 private:
  static constexpr int MAX_YELLOWS = 48;

  void clear();
  uint32_t lapEndAfter(int64_t t) const;
  void begin(Flag f, int64_t t);
  void end(Flag f, uint32_t t);
  void yellow(uint64_t on, uint64_t off, int64_t t);
  void yellowEnd(int64_t t);

  int64_t t0;
  const uint32_t* lines;
  int laps;
  int64_t open[3];  // when a safety car, virtual safety car or red flag began, -1 = none
  // Yellow flags come per marshalling sector: one period while any sector has one.
  uint64_t sectors = 0;
  int64_t yellowFrom = -1, yellowLast = 0;
  uint32_t yellowSpan[MAX_YELLOWS][2];
  int yellows = 0;
};
