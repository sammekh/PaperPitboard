// Seasons and races: the services' answers, put together.
#include <IsoTime.h>
#include <JsonScanner.h>
#include <RaceFetcher.h>
#include <SeasonFetcher.h>
#include <Text.h>
#include <TimeZones.h>
#include <string.h>

#include "support/Check.h"
#include "support/Example.h"

static time_t at(const char* t) { return static_cast<time_t>(isoToMs(t) / 1000); }

static std::string problemOf(Problem p) { return textOf(p).what; }

// ---------------------------------------------------------------- small things

TEST(IsoTimes) {
  CHECK_EQ(isoToMs("1970-01-01 00:00:00"), 0);
  CHECK_EQ(isoToMs("2026-03-08 15:00:00.250000+00:00"), 1772982000250);
  CHECK_EQ(isoToMs("2026-03-08T15:00:00Z"), 1772982000000);
}

TEST(CopiesWholeLetters) {
  char b[5];
  copyText(b, "abc\xC3\xB6");  // the ö would not fit
  CHECK_TEXT(b, "abc");
}

TEST(TimeZonesAreFound) {
  CHECK(timeZoneIndex("Europe/Berlin") >= 0);
  CHECK(timeZoneIndex("UTC") >= 0);
  CHECK(timeZoneIndex("Asia/Calcutta") >= 0);  // what browsers in India say
  CHECK_EQ(timeZoneIndex("Mars/Olympus"), -1);
}

TEST(EveryProblemHasAText) {
  for (int p = 1; p <= static_cast<int>(Problem::Cancelled); p++) CHECK(textOf(static_cast<Problem>(p)).what[0]);
}

// ---------------------------------------------------------------- seasons

struct Services {
  FileSource openF1{""}, jolpica{""};
  SeasonFetcher seasons{openF1, jolpica};
};

TEST(ReadsACalendar) {
  Services s;
  example::addCalendar(s.openF1, 2027);
  Season out;
  CHECK_TEXT(problemOf(s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), out)), "");
  CHECK_EQ(out.year, 2027);
  CHECK_EQ(int{out.rounds}, 4);  // without the tests and the race that was called off
  CHECK_TEXT(out.round[0].name, "Australia");
  CHECK_TEXT(out.round[0].gp, "Australian Grand Prix");
  CHECK_EQ(out.round[0].utcOffset, 660);
  CHECK_EQ(out.round[1].utcOffset, -240);
  CHECK_EQ(int{out.round[0].sprint}, 0);
  CHECK_EQ(int{out.round[1].sprint}, 1);
  CHECK_EQ(out.round[1].session[2], at("2027-05-01 16:00:00"));  // the sprint
  CHECK_TEXT(out.round[2].name, "New Town");                     // a circuit new to the firmware
  CHECK_EQ(out.round[2].session[0], 0u);
  CHECK_TEXT(out.round[3].name, "Abu Dhabi");
}

TEST(FindsTheNextRace) {
  Services s;
  example::addCalendar(s.openF1, 2027);
  Season out;
  s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), out);
  CHECK_EQ(nextRound(out, at("2027-01-01 00:00:00")), 0);
  CHECK_EQ(nextRound(out, at("2027-03-07 05:00:00")), 0);  // still running
  CHECK_EQ(nextRound(out, at("2027-03-07 07:00:00")), 1);
  CHECK_EQ(nextRound(out, at("2027-12-31 00:00:00")), -1);
}

TEST(MovesOnToTheNextSeason) {
  Services s;
  example::addCalendar(s.openF1, 2027);
  Season have, out;
  s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), have);

  // All races run, the next calendar not out yet: the season stays.
  s.jolpica.canned["2028.json?limit=40"] = R"({"MRData":{"total":"0","RaceTable":{"season":"2028","Races":[]}}})";
  CHECK_TEXT(problemOf(s.seasons.fetchSeason(have, at("2027-12-20 12:00:00"), out)), "");
  CHECK_EQ(out.year, 2027);
  // Not even in the new year.
  CHECK_TEXT(problemOf(s.seasons.fetchSeason(have, at("2028-01-05 12:00:00"), out)), "");
  CHECK_EQ(out.year, 2027);

  // Jolpica-F1 has it first, with a race that has no time yet.
  s.jolpica.canned["2028.json?limit=40"] =
      R"({"MRData":{"RaceTable":{"Races":[{"season":"2028","round":"1","raceName":"Bahrain Grand Prix",)"
      R"("Circuit":{"circuitId":"bahrain","Location":{"locality":"Sakhir"}},"date":"2028-03-05","time":"15:00:00Z",)"
      R"("FirstPractice":{"date":"2028-03-03","time":"11:30:00Z"},"Qualifying":{"date":"2028-03-04","time":"15:00:00Z"},)"
      R"("SecondPractice":{"date":"2028-03-03","time":"15:00:00Z"},"ThirdPractice":{"date":"2028-03-04","time":"11:30:00Z"}},)"
      R"({"season":"2028","round":"2","raceName":"Monaco Grand Prix","Circuit":{"circuitId":"monaco"},"date":"2028-05-28"}]}}})";
  s.seasons.fetchSeason(have, at("2027-12-20 12:00:00"), out);
  CHECK_EQ(out.year, 2028);
  CHECK_EQ(int{out.rounds}, 2);
  CHECK_EQ(out.round[0].session[0], at("2028-03-03 11:30:00"));
  CHECK_EQ(out.round[0].session[3], at("2028-03-04 15:00:00"));
  CHECK_EQ(int{out.round[0].estimated}, 0);
  CHECK_EQ(int{out.round[1].estimated}, 1);

  // Then OpenF1.
  example::addCalendar(s.openF1, 2028);
  s.seasons.fetchSeason(have, at("2027-12-20 12:00:00"), out);
  CHECK_EQ(out.year, 2028);
  CHECK_EQ(int{out.rounds}, 4);
}

TEST(KeepsTheSeasonOnTrouble) {
  Services s;
  s.openF1.failAt[1] = Problem::Busy;
  Season out;
  CHECK_TEXT(problemOf(s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), out)),
             problemOf(Problem::Busy));
}

TEST(AddsLastYearsWinners) {
  Services s;
  example::addCalendar(s.openF1, 2027);
  s.jolpica.canned["2026/results/1.json?limit=40"] =
      R"({"MRData":{"RaceTable":{"Races":[{"round":"1","Circuit":{"circuitId":"albert_park"},"Results":[{"Driver":{"familyName":"Somebody"}}]}]}}})";
  Season out;
  s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), out);
  CHECK_TEXT(out.round[0].winner, "Somebody");
  CHECK_EQ(out.round[0].winnerYear, 2026);
}

TEST(ReadsStandings) {
  Services s;
  example::addCalendar(s.openF1, 2027);
  example::addStandings(s.jolpica, 2026, 24);
  Season season;
  s.seasons.fetchSeason(BUILT_IN_SEASON, at("2027-01-10 12:00:00"), season);
  Standings out;
  // Before the first race: last year's.
  CHECK_TEXT(problemOf(s.seasons.fetchStandings(season, at("2027-01-10 12:00:00"), false, out)), "");
  CHECK_EQ(out.season, 2026);
  CHECK_EQ(int{out.count}, 20);
  CHECK_EQ(out.row[0].points10, 2505);
  CHECK_TEXT(out.row[1].name, "Driver ABX");
  // After it: this year's, or last year's until they are out.
  s.jolpica.canned["2027/constructorstandings.json?limit=40"] =
      R"({"MRData":{"StandingsTable":{"season":"2027","StandingsLists":[]}}})";
  s.seasons.fetchStandings(season, at("2027-03-07 08:00:00"), true, out);
  CHECK_EQ(out.season, 2026);
  CHECK_TEXT(out.row[2].name, "Haas");
  example::addStandings(s.jolpica, 2027, 1);
  s.seasons.fetchStandings(season, at("2027-03-07 08:00:00"), true, out);
  CHECK_EQ(out.season, 2027);
  CHECK_EQ(out.round, 1);
}

TEST(BuiltInSeasonIsSound) {
  CHECK(BUILT_IN_SEASON.rounds >= 20);
  for (int i = 0; i < BUILT_IN_SEASON.rounds; i++) {
    const Round& r = BUILT_IN_SEASON.round[i];
    CHECK(r.name[0] && r.gp[0] && r.start());
    CHECK(trackByKey(r.circuitKey));
    if (i) CHECK(r.start() > BUILT_IN_SEASON.round[i - 1].start());
  }
  CHECK(BUILT_IN_DRIVERS.count >= 20);
  CHECK(BUILT_IN_TEAMS.count >= 10);
}

// ---------------------------------------------------------------- races

struct Races {
  FileSource openF1{""}, jolpica{""};
  QuietProgress progress;
  RaceFetcher fetcher{openF1, jolpica, progress};
  RaceList list;
  Race race;
};

TEST(ListsTheRacesOfASeason) {
  Races r;
  example::addOpenF1(r.openF1);
  CHECK_TEXT(problemOf(r.fetcher.fetchList(2026, at("2026-04-01 00:00:00"), r.list)), "");
  CHECK_EQ(int{r.list.count}, 2);  // without the one called off and the one still to come
  CHECK_TEXT(r.list.race[0].name, "Bahrain");
  CHECK_EQ(int{r.list.race[0].day}, 8);
  CHECK_TEXT(r.list.race[1].name, "New, Town");
  CHECK(r.list.race[1].track == nullptr);
  // Open to everybody only half an hour after the end.
  CHECK_TEXT(problemOf(r.fetcher.fetchList(2026, at("2026-03-08 17:20:00"), r.list)), problemOf(Problem::NoRaces));
}

TEST(LoadsARaceFromOpenF1) {
  Races r;
  example::addOpenF1(r.openF1);
  r.fetcher.fetchList(2026, 0, r.list);
  CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), "");
  const Race& x = r.race;
  CHECK_EQ(int{x.laps}, example::LAPS);
  CHECK_EQ(int{x.drivers}, example::CARS);
  CHECK_TEXT(x.driver[0].code, "AAX");
  CHECK_TEXT(x.driver[0].name, "Driver AAX");
  CHECK_TEXT(x.driver[0].stints, "M10H20");
  CHECK_EQ(int{x.driver[19].laps}, 12);  // retired: last
  CHECK_TEXT(x.driver[19].code, "ADX");
  CHECK_EQ(x.driver[0].line[0], 0u);
  CHECK(x.driver[0].line[1] > 93000 && x.driver[0].line[1] < 95000);  // the first lap, worked out
  CHECK(x.tyresKnown && x.stopsKnown && x.flagsKnown);
  CHECK_EQ(int{x.events}, 4);
  const auto event = [&](Flag f) {
    for (int i = 0; i < x.events; i++)
      if (x.event[i].flag == f) return x.event[i];
    return RaceEvent{};
  };
  CHECK_EQ(event(Flag::SafetyCar).from, 600000u);
  CHECK(event(Flag::SafetyCar).to > 900000);  // to the end of that lap
  CHECK_EQ(event(Flag::Virtual).to, 1260000u);
  CHECK_EQ(event(Flag::Red).to, 2000000u);
  CHECK_EQ(event(Flag::Yellow).from, 100000u);  // two sectors, one period
  CHECK_EQ(event(Flag::Yellow).to, 140000u);
}

TEST(SaysHowFarItIs) {
  Races r;
  example::addOpenF1(r.openF1);
  r.fetcher.fetchList(2026, 0, r.list);
  r.fetcher.fetchRace(r.list.race[0], r.race);
  CHECK_EQ(r.progress.said.size(), 4u);
  CHECK_TEXT(r.progress.said[1], "Loading lap times (2 of 4)");
}

TEST(AnswersMayArriveInAnyPieces) {
  for (const size_t pieces : {1, 7, 100000}) {
    Races r;
    example::addOpenF1(r.openF1);
    r.openF1.pieces = pieces;
    r.fetcher.fetchList(2026, 0, r.list);
    CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), "");
    CHECK_TEXT(r.race.driver[5].code, "AGX");
  }
}

TEST(AFlagFailureIsNoReasonToGiveUp) {
  Races r;
  example::addOpenF1(r.openF1);
  r.fetcher.fetchList(2026, 0, r.list);
  r.openF1.failAt[5] = Problem::ServiceDown;  // the list, drivers, laps, stints, race control
  CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), "");
  CHECK(!r.race.flagsKnown);
}

TEST(OtherFailuresAreReported) {
  for (const int request : {2, 3, 4}) {
    Races r;
    example::addOpenF1(r.openF1);
    r.fetcher.fetchList(2026, 0, r.list);
    r.openF1.failAt[request] = Problem::Busy;
    CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), problemOf(Problem::Busy));
  }
  Races r;
  example::addOpenF1(r.openF1);
  r.fetcher.fetchList(2026, 0, r.list);
  CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[1], r.race)), problemOf(Problem::NotFound));  // no such data
}

TEST(LoadsARaceFromJolpica) {
  Races r;
  example::addJolpica(r.jolpica);
  CHECK_TEXT(problemOf(r.fetcher.fetchList(2011, 0, r.list)), "");
  CHECK_EQ(int{r.list.count}, 2);
  CHECK_TEXT(r.list.race[1].name, "Old Town");
  CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), "");
  const Race& x = r.race;
  CHECK_EQ(int{x.laps}, example::LAPS);
  CHECK_EQ(int{x.drivers}, example::CARS);
  CHECK_TEXT(x.driver[0].code, "XAA");  // from the name
  CHECK_TEXT(x.driver[0].name, "Xaas\xC3\xB6n");
  CHECK_TEXT(x.driver[1].code, "ABX");
  CHECK_TEXT(x.driver[0].stints, "?10?20");
  CHECK(!x.tyresKnown && x.stopsKnown && !x.flagsKnown);
  // The 50 minutes the race was stopped are cut short, and shown as a red flag.
  CHECK_EQ(int{x.events}, 1);
  CHECK(x.event[0].flag == Flag::Red);
  CHECK(x.driver[0].line[x.laps] < 60 * 60 * 1000);
}

TEST(AnUnfinishedAnswerIsNotTaken) {
  Races r;
  example::addJolpica(r.jolpica);
  std::string& laps = r.jolpica.canned["2011/1/laps.json?limit=100&offset=200"];
  laps.resize(laps.size() / 2);
  r.fetcher.fetchList(2011, 0, r.list);
  CHECK_TEXT(problemOf(r.fetcher.fetchRace(r.list.race[0], r.race)), problemOf(Problem::BadAnswer));
}
