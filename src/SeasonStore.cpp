#include "SeasonStore.h"

#include <Log.h>
#include <stddef.h>
#include <string.h>

#include <new>

#include "Store.h"

SeasonStore seasonStore;

// The names carry the layout's version: after a change to the structs, old data is ignored.
static constexpr const char *SEASON = "season1", *DRIVERS = "drivers1", *TEAMS = "teams1";

static size_t sizeOf(const Season& s) { return offsetof(Season, round) + s.rounds * sizeof(Round); }
static size_t sizeOf(const Standings& s) { return offsetof(Standings, row) + s.count * sizeof(Standings::Row); }

template <class T>
static void loadOr(const char* key, T& out, const T& builtIn) {
  memset(&out, 0, sizeof out);
  const size_t n = Store::getBlob(key, &out, sizeof out);
  // A firmware update may bring a newer season than the last sync did.
  bool good = n > 4 && n == sizeOf(out);
  if constexpr (requires { out.year; }) {
    good = good && out.rounds <= MAX_ROUNDS && out.year >= builtIn.year;
  } else {
    good = good && out.count <= MAX_STANDINGS && out.season >= builtIn.season;
  }
  if (!good) out = builtIn;
}

void SeasonStore::load() {
  loadOr(SEASON, current.season, BUILT_IN_SEASON);
  loadOr(DRIVERS, current.drivers, BUILT_IN_DRIVERS);
  loadOr(TEAMS, current.teams, BUILT_IN_TEAMS);
  LOG_INF("SEA", "season %d, %d rounds; standings %d after round %d", current.season.year, current.season.rounds,
          current.drivers.season, current.drivers.round);
}

bool SeasonStore::poll() {
  if (!changed) return false;
  const Lock l(lock);
  if (fresh) current = *fresh;
  fresh.reset();
  changed = false;
  return true;
}

void SeasonStore::copy(Season& out) {
  const Lock l(lock);
  out = fresh ? fresh->season : current.season;
}

void SeasonStore::update(const Season* s, const Standings* drivers, const Standings* teams) {
  {
    const Lock l(lock);
    if (!fresh) fresh.reset(new (std::nothrow) Data(current));
    if (fresh) {  // without memory for it, the next start shows it
      const auto take = [&](auto& to, const auto* from) {
        if (!from || (sizeOf(to) == sizeOf(*from) && memcmp(&to, from, sizeOf(to)) == 0)) return;
        to = *from;
        changed = true;
      };
      take(fresh->season, s);
      take(fresh->drivers, drivers);
      take(fresh->teams, teams);
      if (!changed) fresh.reset();
    }
  }
  if (s) Store::setBlob(SEASON, s, sizeOf(*s));
  if (drivers) Store::setBlob(DRIVERS, drivers, sizeOf(*drivers));
  if (teams) Store::setBlob(TEAMS, teams, sizeOf(*teams));
}
