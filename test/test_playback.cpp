// Playing a race back.
#include <Playback.h>
#include <RaceFetcher.h>
#include <string.h>

#include "components/Ui.h"
#include "support/Check.h"
#include "support/Example.h"

struct Example {
  Race race;
  Playback play;
  Example() {
    FileSource openF1(""), jolpica("");
    QuietProgress progress;
    example::addOpenF1(openF1);
    RaceFetcher f(openF1, jolpica, progress);
    RaceList list;
    f.fetchList(2026, 0, list);
    f.fetchRace(list.race[0], race);
    play.open(&race);
  }
  uint32_t end(int driver) const { return race.driver[driver].line[race.driver[driver].laps]; }
};

TEST(PlaysAtTheChosenSpeed) {
  Example e;
  e.play.set({20, true});
  CHECK(e.play.advance(1000));
  CHECK_EQ(e.play.time(), 20000u);
  e.play.paused = true;
  CHECK(!e.play.advance(1000));
}

TEST(OrdersTheCars) {
  Example e;
  Car cars[MAX_DRIVERS];
  for (int i = 0; i < 100; i++) e.play.advance(1000);
  CHECK_EQ(e.play.standings(cars), example::CARS);
  for (int i = 1; i < example::CARS; i++) CHECK(cars[i].out || cars[i - 1].progress >= cars[i].progress);
  while (!e.play.over()) e.play.advance(1000);
  e.play.standings(cars);
  CHECK_EQ(cars[0].driver, 0);
  CHECK(cars[0].finished);
  CHECK(cars[example::CARS - 1].out);
}

TEST(LapKeysGoFromLineToLine) {
  Example e;
  const uint32_t* line = e.race.driver[0].line;
  e.play.lap(1);
  CHECK_EQ(e.play.time(), line[1]);
  e.play.lap(1);
  CHECK_EQ(e.play.time(), line[2]);
  e.play.lap(-1);
  CHECK_EQ(e.play.time(), line[1]);
  for (int i = 0; i < 100; i++) e.play.lap(1);
  CHECK_EQ(e.play.time(), line[example::LAPS]);
  for (int i = 0; i < 100; i++) e.play.lap(-1);
  CHECK_EQ(e.play.time(), 0u);
}

TEST(ShowsFlagsOnlyIfWanted) {
  Example e;
  while (e.play.time() < 620000) e.play.advance(1000);
  CHECK(e.play.event() && e.play.event()->flag == Flag::SafetyCar);
  e.play.set({10, false});
  CHECK(!e.play.event());
}

TEST(StopsWhenAllCarsAreHome) {
  Example e;
  int seconds = 0;
  while (!e.play.paused && seconds < 1000) {
    CHECK(!e.play.done());
    e.play.advance(1000);
    seconds++;
  }
  CHECK(e.play.done());
  CHECK(e.play.over());
  CHECK(!e.play.advance(1000));
}

TEST(PicksDriversInRunningOrder) {
  Example e;
  while (e.play.time() < 1500000) e.play.advance(1000);
  Car cars[MAX_DRIVERS];
  const int n = e.play.standings(cars);
  e.play.follow(1);
  CHECK_EQ(e.play.followed, cars[1].driver);
  e.play.follow(-1);
  e.play.follow(-1);  // from the leader up: the last one still racing
  CHECK_EQ(e.play.followed, cars[n - 2].driver);
}

TEST(FindsTheTyreOfALap) {
  CHECK_EQ(Playback::tyreOn("S10M20H5", 1), 'S');
  CHECK_EQ(Playback::tyreOn("S10M20H5", 10), 'S');
  CHECK_EQ(Playback::tyreOn("S10M20H5", 11), 'M');
  CHECK_EQ(Playback::tyreOn("S10M20H5", 40), 'H');
}
