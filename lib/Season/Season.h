#pragma once

#include <stdint.h>
#include <time.h>

// A season as the screens show it: built in for the first start, then kept up
// to date (and replaced by the next one when it is over) by SeasonSync.

constexpr int MAX_ROUNDS = 30;
constexpr int SESSIONS = 5;  // Practice 1, Practice 2 / Sprint Qualifying, Practice 3 / Sprint, Qualifying, Race
constexpr int RACE = 4;

struct Round {
  uint32_t session[SESSIONS];  // UTC; 0: no time published
  uint16_t circuitKey;         // OpenF1's, 0 = unknown
  int16_t utcOffset;           // at the circuit, minutes: for the weekend's dates as printed there
  uint16_t winnerYear;         // when the race was held here before, 0 = never seen
  uint8_t sprint;
  uint8_t estimated;  // the race has only a date: its time is a guess
  char name[20];      // short: "Abu Dhabi"
  char gp[32];        // "Abu Dhabi Grand Prix"
  char winner[16];    // of winnerYear, family name

  time_t start() const { return static_cast<time_t>(session[RACE]); }
};

struct Season {
  uint16_t year;
  uint8_t rounds;
  Round round[MAX_ROUNDS];
};

constexpr int RACE_LENGTH_S = 2 * 3600;  // a race counts as run this long after its start

// The race to count down to: the first not over at now; -1 when the season is over.
int nextRound(const Season& s, time_t now);

constexpr int MAX_STANDINGS = 30;

struct Standings {
  uint16_t season;
  uint16_t round;  // after how many rounds; 0: none yet
  uint8_t count;
  struct Row {
    char name[22];
    uint16_t points10;  // tenths of a point: shortened races give halves
  } row[MAX_STANDINGS];
};

extern const Season BUILT_IN_SEASON;
extern const Standings BUILT_IN_DRIVERS, BUILT_IN_TEAMS;

// "Haas F1 Team" -> "Haas"
const char* shortTeamName(const char* name);
