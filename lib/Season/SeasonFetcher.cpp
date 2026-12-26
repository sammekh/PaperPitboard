#include "SeasonFetcher.h"

#include <stdio.h>

#include <memory>
#include <new>

#include "SeasonBuilder.h"

Problem SeasonFetcher::calendar(int year, const Season& have, Season& out) {
  char path[48];
  {
    SeasonBuilder b(out, static_cast<uint16_t>(year));
    OpenF1Meetings meetings(b);
    snprintf(path, sizeof path, "meetings?year=%d", year);
    Problem p = openF1.get(path, meetings);
    if (p == Problem::None) {
      OpenF1Sessions sessions(b);
      snprintf(path, sizeof path, "sessions?year=%d", year);
      p = openF1.get(path, sessions);
    }
    if (p == Problem::None && b.finish(have)) return p;
    if (p != Problem::None && p != Problem::NotFound) return p;
  }
  // OpenF1 doesn't have it yet: perhaps Jolpica-F1 does.
  SeasonBuilder b(out, static_cast<uint16_t>(year));
  JolpicaCalendar races(b);
  snprintf(path, sizeof path, "%d.json?limit=40", year);
  const Problem p = jolpica.get(path, races);
  if (p != Problem::None) return p;
  return b.finish(have) ? Problem::None : Problem::SeasonNotOut;
}

Problem SeasonFetcher::fetchSeason(const Season& have, time_t now, Season& out) {
  int year = have.year;
  if (now) {
    tm t;
    gmtime_r(&now, &t);
    if (t.tm_year + 1900 > year) year = t.tm_year + 1900;
  }
  Problem p = calendar(year, have, out);
  if ((p == Problem::SeasonNotOut || p == Problem::NotFound) && year > have.year) {
    out = have;  // a new year, but its calendar isn't out: the old season stays
    return Problem::None;
  }
  if (p != Problem::None) return p;
  if (now && nextRound(out, now) < 0) {  // all races run: on to the next season, if it is out
    std::unique_ptr<Season> next(new (std::nothrow) Season);
    if (!next) return Problem::OutOfMemory;
    p = calendar(out.year + 1, out, *next);
    if (p == Problem::None) out = *next;
    if (p != Problem::None && p != Problem::SeasonNotOut && p != Problem::NotFound) return p;
  }
  // Who won there the year before: settled once the season is under way.
  if (!now || now < out.round[0].start()) {
    LastWinners winners(out, static_cast<uint16_t>(out.year - 1));
    char path[48];
    snprintf(path, sizeof path, "%d/results/1.json?limit=40", out.year - 1);
    if (jolpica.get(path, winners) == Problem::Cancelled) return Problem::Cancelled;  // else those known stay
  }
  return Problem::None;
}

Problem SeasonFetcher::standings(int year, bool teams, Standings& out) {
  char path[48];
  snprintf(path, sizeof path, "%d/%sstandings.json?limit=40", year, teams ? "constructor" : "driver");
  StandingsReader reader(out, teams);
  return jolpica.get(path, reader);
}

Problem SeasonFetcher::fetchStandings(const Season& season, time_t now, bool teams, Standings& out) {
  const bool begun = now >= season.round[0].start() + RACE_LENGTH_S;
  Problem p = Problem::None;
  out.count = 0;
  if (begun) p = standings(season.year, teams, out);
  if (p == Problem::None && !out.count) p = standings(season.year - 1, teams, out);
  if (p == Problem::None && !out.count) p = Problem::NotFound;
  return p;
}
