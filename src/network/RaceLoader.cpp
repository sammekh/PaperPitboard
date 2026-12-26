#include "RaceLoader.h"

#include <HalClock.h>
#include <HalSystem.h>
#include <Log.h>
#include <Text.h>

#include <new>

#include "NetTask.h"

RaceLoader raceLoader;

// ---------------------------------------------------------------- main task

void RaceLoader::requestList(int year) {
  const bool fresh = listIs == State::Ready && time(nullptr) - listTime < 3 * 3600;
  if (year == wantedYear && (listIs == State::Loading || fresh)) return;
  {
    const Lock l(lock);
    wantedYear = year;
    races.count = 0;
    newList.reset();
    listDone = false;
    listIs = State::Loading;
    text[0] = '\0';
    wantList = true;
  }
  netTask.kick();
}

void RaceLoader::requestRace(int index) {
  if (listIs != State::Ready || index < 0 || index >= races.count) return;
  if (races.race[index].key == wantedEntry.key && (raceIs == State::Ready || raceIs == State::Loading)) return;
  wantedEntry = races.race[index];
  loaded.reset();  // room for the new one
  {
    const Lock l(lock);
    newRace.reset();
    raceDone = false;
    raceIs = State::Loading;
    copyText(text, "Connecting...");
    wantRace = true;
  }
  netTask.kick();
}

void RaceLoader::retry() {
  const Lock l(lock);
  if (listIs == State::Failed) {
    listIs = State::Loading;
    wantList = true;
  } else if (raceIs == State::Failed) {
    raceIs = State::Loading;
    copyText(text, "Connecting...");
    wantRace = true;
  } else {
    return;
  }
  netTask.kick();
}

bool RaceLoader::poll() {
  if (!changed) return false;
  const Lock l(lock);
  changed = false;
  if (listDone) {
    listDone = false;
    failure = listProblem;
    if (newList) {
      races = *newList;
      newList.reset();
      listTime = time(nullptr);
    }
    listIs = listProblem == Problem::None ? State::Ready : State::Failed;
  }
  if (raceDone) {
    raceDone = false;
    failure = raceProblem;
    loaded = std::move(newRace);
    raceIs = raceProblem == Problem::None        ? State::Ready
             : raceProblem == Problem::Cancelled ? State::None
                                                 : State::Failed;
  }
  return true;
}

const char* RaceLoader::progressText() {
  const Lock l(lock);
  if (pauseS) {
    snprintf(shown, sizeof shown, "Service busy: going on in %d s", pauseS);
  } else {
    copyText(shown, text);
  }
  return shown;
}

// ---------------------------------------------------------------- network task

bool RaceLoader::stopped() const { return wanted() || netTask.setupWanted(); }

void RaceLoader::say(const char* t) {
  const Lock l(lock);
  copyText(text, t);
  changed = true;
}

void RaceLoader::pause(int seconds) {
  const Lock l(lock);
  pauseS = seconds;
  changed = true;
}

void RaceLoader::finish(bool isList, Problem p) {
  const Lock l(lock);
  // If something newer was asked for meanwhile, this result is of no use.
  if (isList && !wantList) {
    listProblem = p;
    listDone = true;
  }
  if (!isList && !wantRace) {
    raceProblem = p;
    raceDone = true;
  }
  changed = true;
}

void RaceLoader::fail(Problem p) {
  const bool forList = wantList, race = wantRace;
  wantList = false;
  wantRace = false;
  if (forList) finish(true, p);
  if (race) finish(false, p);
}

void RaceLoader::work(DataSource& openF1, DataSource& jolpica) {
  RaceFetcher fetcher(openF1, jolpica, *this);
  if (wantList) {
    int year;
    {
      const Lock l(lock);
      year = wantedYear;
      wantList = false;
    }
    std::unique_ptr<RaceList> list(new (std::nothrow) RaceList);
    const Problem p = list ? fetcher.fetchList(year, HalClock::now(), *list) : Problem::OutOfMemory;
    if (p == Problem::None) {
      const Lock l(lock);
      if (!wantList) newList = std::move(list);
    }
    finish(true, p);
  } else if (wantRace) {
    RaceEntry e;
    {
      const Lock l(lock);
      e = wantedEntry;
      wantRace = false;
    }
    std::unique_ptr<Race> r(new (std::nothrow) Race);
    const Problem p = r ? fetcher.fetchRace(e, *r) : Problem::OutOfMemory;
    LOG_INF("RAC", "%s %d: problem %d, heap %u, lowest %u", e.name, e.year, static_cast<int>(p),
            static_cast<unsigned>(HalSystem::freeHeap()), static_cast<unsigned>(HalSystem::lowestHeap()));
    if (p == Problem::None) {
      const Lock l(lock);
      if (!wantRace) newRace = std::move(r);
    }
    finish(false, p);
  }
}
