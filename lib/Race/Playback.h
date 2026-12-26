#pragma once

#include "Race.h"

// A car at one moment of the race.
struct Car {
  int driver;      // index in Race::driver
  float progress;  // laps done, with the part of the current one
  bool out;        // retired by now
  bool finished;
  uint32_t end;  // when it finished or retired
};

struct ReplayOptions {
  uint8_t speed = 10;  // race seconds per second
  bool flags = true;
};

// Where a replay stands: the race, the time in it, the driver picked.
class Playback {
 public:
  void open(const Race* race);  // from the start; nullptr: nothing loaded
  void set(const ReplayOptions& o) { options = o; }
  const Race* race() const { return r; }

  // Playing. advance() returns true if the picture changes.
  bool advance(uint32_t realMs);
  void lap(int dir);  // to the winner's next (1) or last (-1) lap line
  void toStart() { t = 0; }
  bool done() const { return r && t >= length; }  // all cars are home
  bool paused = false;

  uint32_t time() const { return t; }
  uint32_t winnerTime() const { return raceEnd; }  // the race is over from here on
  bool over() const { return t >= raceEnd; }
  const RaceEvent* event() const;  // the flag out now, nullptr = none

  // Cars in running order; retired ones last. Returns how many.
  int standings(Car (&cars)[MAX_DRIVERS]) const;
  uint32_t when(int driver, float progress) const;  // the driver got there
  static char tyreOn(const char* stints, int lap);

  // The driver picked: index in Race::driver, -1 = none.
  int followed = -1;
  void follow(int dir);          // one place down (1) or up (-1) in the running order
  void followFinisher(int dir);  // the same in the finishing order, for the lap chart
  int chartDriver() const { return followed < 0 ? 0 : followed; }

 private:
  float progress(int driver, uint32_t at) const;
  uint32_t finish(int driver) const { return r->driver[driver].line[r->driver[driver].laps]; }

  const Race* r = nullptr;
  ReplayOptions options;
  uint32_t t = 0;
  uint32_t raceEnd = 0;  // the winner's finish
  uint32_t length = 0;   // the last car's
};
