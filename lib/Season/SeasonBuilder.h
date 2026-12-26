#pragma once

#include <CsvReader.h>
#include <JsonScanner.h>

#include "Season.h"

// Puts a season together from the services' answers.
//
// From OpenF1: OpenF1Meetings (the names of the weekends), then OpenF1Sessions
// (their times). From Jolpica-F1, for a season OpenF1 doesn't have yet:
// JolpicaCalendar. LastWinners adds who won there the year before.

class SeasonBuilder {
 public:
  // out: not touched before finish(). keep: an earlier version of the same or the
  // previous season, for what the services don't tell again (old winners).
  SeasonBuilder(Season& work, uint16_t year);

  // Rounds in date order, without those that have no race. False: no race at all.
  bool finish(const Season& keep);

  Season& season;

 private:
  friend class OpenF1Meetings;
  friend class OpenF1Sessions;
  friend class JolpicaCalendar;

  Round* add();
  void name(Round& r, const char* gp, const char* place);

  uint16_t meeting[MAX_ROUNDS] = {};
};

class OpenF1Meetings : public CsvReader {
 public:
  explicit OpenF1Meetings(SeasonBuilder& b);

 protected:
  void onRow(const char* const* v) override;
  void onRestart() override;

 private:
  SeasonBuilder& b;
};

class OpenF1Sessions : public CsvReader {
 public:
  explicit OpenF1Sessions(SeasonBuilder& b);

 protected:
  void onRow(const char* const* v) override;

 private:
  SeasonBuilder& b;
};

class JolpicaCalendar : public JsonScanner {
 public:
  explicit JolpicaCalendar(SeasonBuilder& b) : b(b) {}

 protected:
  void onValue(const char* key, const char* value) override;
  void onObjectStart(const char* key) override;
  void onRestart() override;

 private:
  SeasonBuilder& b;
  Round* r = nullptr;
  char gp[32] = "", circuit[24] = "", place[20] = "", date[12] = "";
};

// Jolpica-F1's results/1.json: the winners of one season, by circuit.
class LastWinners : public JsonScanner {
 public:
  LastWinners(Season& s, uint16_t year) : s(s), year(year) {}

 protected:
  void onValue(const char* key, const char* value) override;

 private:
  Season& s;
  uint16_t year;
  int circuitKey = 0;
};

class StandingsReader : public JsonScanner {
 public:
  StandingsReader(Standings& out, bool teams) : out(out), teams(teams) {}

 protected:
  void onValue(const char* key, const char* value) override;
  void onRestart() override;

 private:
  Standings& out;
  bool teams;
  uint16_t points10 = 0;
  bool pending = false;  // points read, the name still to come
};
