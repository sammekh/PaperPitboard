#pragma once

#include <DataSource.h>
#include <Mutex.h>
#include <RaceFetcher.h>
#include <time.h>

#include <memory>

// Season lists and races for the replay, loaded when they are picked. The main
// task asks and takes the result over in poll(); the network task does the work.
// Nothing is kept in flash, and only one race at a time is in memory.
class RaceLoader : private Progress {
 public:
  enum class State : uint8_t { None, Loading, Ready, Failed };

  // Main task.
  void requestList(int year);              // nothing happens if that season is loaded or loading
  void requestRace(int index);             // in list(); frees the race loaded before
  void retry();                            // what failed last
  bool poll();                             // true: draw again
  int year() const { return wantedYear; }  // of the list, 0 = none yet
  State listState() const { return listIs; }
  State raceState() const { return raceIs; }
  const RaceList& list() const { return races; }
  const Race* race() const { return raceIs == State::Ready ? loaded.get() : nullptr; }
  const RaceEntry& requested() const { return wantedEntry; }
  Problem problem() const { return failure; }
  const char* progressText();  // while loading

  // Network task.
  bool wanted() const { return wantList || wantRace; }
  void work(DataSource& openF1, DataSource& jolpica);
  void fail(Problem p);  // the work can't even start: no Wi-Fi
  Progress& progress() { return *this; }

 private:
  void say(const char* text) override;
  void pause(int seconds) override;
  bool stopped() const override;
  void finish(bool isList, Problem p);

  mutable Mutex lock;
  volatile bool wantList = false, wantRace = false, changed = false;
  volatile State listIs = State::None, raceIs = State::None;
  int wantedYear = 0;
  RaceEntry wantedEntry{};
  RaceList races;                // main task
  std::unique_ptr<Race> loaded;  // main task
  std::unique_ptr<RaceList> newList;
  std::unique_ptr<Race> newRace;
  Problem listProblem = Problem::None, raceProblem = Problem::None, failure = Problem::None;
  bool listDone = false, raceDone = false;
  time_t listTime = 0;
  char text[48] = "", shown[64] = "";
  int pauseS = 0;
};

extern RaceLoader raceLoader;
