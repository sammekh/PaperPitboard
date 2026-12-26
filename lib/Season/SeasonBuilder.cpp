#include "SeasonBuilder.h"

#include <IsoTime.h>
#include <Text.h>
#include <Tracks.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

SeasonBuilder::SeasonBuilder(Season& work, uint16_t year) : season(work) {
  memset(&season, 0, sizeof season);
  season.year = year;
}

Round* SeasonBuilder::add() {
  if (season.rounds >= MAX_ROUNDS) return nullptr;
  Round* r = &season.round[season.rounds++];
  memset(r, 0, sizeof *r);
  return r;
}

void SeasonBuilder::name(Round& r, const char* gp, const char* place) {
  const Track* t = trackByKey(r.circuitKey);
  copyText(r.name, t ? t->name : place);
  copyText(r.gp, gp);
}

bool SeasonBuilder::finish(const Season& keep) {
  // Only weekends with a race: this drops tests and cancelled races.
  int n = 0;
  for (int i = 0; i < season.rounds; i++)
    if (season.round[i].session[RACE]) season.round[n++] = season.round[i];
  season.rounds = static_cast<uint8_t>(n);
  for (int i = 1; i < n; i++)
    for (int k = i; k > 0 && season.round[k].session[RACE] < season.round[k - 1].session[RACE]; k--) {
      const Round swap = season.round[k];
      season.round[k] = season.round[k - 1];
      season.round[k - 1] = swap;
    }
  for (int i = 0; i < n; i++)
    for (int k = 0; k < keep.rounds; k++)
      if (keep.round[k].circuitKey && keep.round[k].circuitKey == season.round[i].circuitKey) {
        season.round[i].winnerYear = keep.round[k].winnerYear;
        memcpy(season.round[i].winner, keep.round[k].winner, sizeof season.round[i].winner);
      }
  return n > 0;
}

// ---------------------------------------------------------------- OpenF1

static const char* const MEETING_COLUMNS[] = {"meeting_key", "circuit_key", "meeting_name", "location", "gmt_offset"};
static const char* const SESSION_COLUMNS[] = {"meeting_key", "session_name", "date_start", "is_cancelled"};

OpenF1Meetings::OpenF1Meetings(SeasonBuilder& b) : CsvReader(MEETING_COLUMNS, 5), b(b) {}

void OpenF1Meetings::onRestart() { b.season.rounds = 0; }

void OpenF1Meetings::onRow(const char* const* v) {
  if (strstr(v[2], "Testing")) return;
  Round* r = b.add();
  if (!r) return;
  b.meeting[b.season.rounds - 1] = static_cast<uint16_t>(atoi(v[0]));
  r->circuitKey = static_cast<uint16_t>(atoi(v[1]));
  int h = 0, m = 0;
  sscanf(v[4], "%d:%d", &h, &m);
  r->utcOffset = static_cast<int16_t>(h * 60 + (v[4][0] == '-' ? -m : m));
  b.name(*r, v[2], v[3]);
}

OpenF1Sessions::OpenF1Sessions(SeasonBuilder& b) : CsvReader(SESSION_COLUMNS, 4), b(b) {}

void OpenF1Sessions::onRow(const char* const* v) {
  static const struct {
    const char* name;
    int8_t slot;
  } SLOTS[] = {{"Practice 1", 0}, {"Practice 2", 1}, {"Sprint Qualifying", 1}, {"Sprint Shootout", 1},
               {"Practice 3", 2}, {"Sprint", 2},     {"Qualifying", 3},        {"Race", RACE}};
  const int key = atoi(v[0]);
  for (int i = 0; i < b.season.rounds; i++) {
    if (b.meeting[i] != key) continue;
    for (const auto& s : SLOTS) {
      if (strcmp(s.name, v[1]) != 0) continue;
      Round& r = b.season.round[i];
      if (strncmp(v[1], "Sprint", 6) == 0) r.sprint = 1;
      if (strcmp(v[3], "True") != 0) r.session[s.slot] = static_cast<uint32_t>(isoToMs(v[2]) / 1000);
    }
  }
}

// ---------------------------------------------------------------- Jolpica-F1

void JolpicaCalendar::onRestart() {
  b.season.rounds = 0;
  r = nullptr;
}

void JolpicaCalendar::onObjectStart(const char* key) {
  if (r && strcmp(key, "Sprint") == 0) r->sprint = 1;
}

// A race: round, raceName, Circuit {circuitId, Location {locality}}, date, time,
// then FirstPractice {date, time} and so on for the other sessions.
void JolpicaCalendar::onValue(const char* key, const char* v) {
  if (strcmp(key, "round") == 0) {
    r = nullptr;
    gp[0] = circuit[0] = place[0] = date[0] = '\0';
  } else if (strcmp(key, "raceName") == 0) {
    copyText(gp, v);
  } else if (strcmp(key, "circuitId") == 0) {
    copyText(circuit, v);
  } else if (strcmp(key, "locality") == 0) {
    copyText(place, v);
  } else if (strcmp(key, "date") == 0) {
    copyText(date, v);
    if (!r && gp[0]) {  // the race itself comes first
      r = b.add();
      if (!r) return;
      if (const Track* t = trackById(circuit)) r->circuitKey = t->circuitKey;
      b.name(*r, gp, place);
      if (const Track* t = trackById(circuit)) copyText(r->name, t->name);
      char iso[24];
      snprintf(iso, sizeof iso, "%sT13:00:00", date);
      r->session[RACE] = static_cast<uint32_t>(isoToMs(iso) / 1000);
      r->estimated = 1;
    }
  } else if (strcmp(key, "time") == 0 && r) {
    char iso[32];
    snprintf(iso, sizeof iso, "%sT%s", date, v);
    const uint32_t t = static_cast<uint32_t>(isoToMs(iso) / 1000);
    if (!t) return;
    if (r->estimated) {
      r->session[RACE] = t;
      r->estimated = 0;
      return;
    }
    // The other sessions, sorted into their slots by time.
    uint32_t in = t;
    for (int i = 0; i < RACE; i++) {
      if (!r->session[i]) {
        r->session[i] = in;
        break;
      }
      if (in < r->session[i]) {
        const uint32_t swap = r->session[i];
        r->session[i] = in;
        in = swap;
      }
    }
  }
}

void LastWinners::onValue(const char* key, const char* v) {
  if (strcmp(key, "circuitId") == 0) {
    const Track* t = trackById(v);
    circuitKey = t ? t->circuitKey : 0;
  } else if (strcmp(key, "familyName") == 0 && circuitKey) {
    for (int i = 0; i < s.rounds; i++)
      if (s.round[i].circuitKey == circuitKey) {
        copyText(s.round[i].winner, v);
        s.round[i].winnerYear = year;
      }
    circuitKey = 0;
  }
}

void StandingsReader::onRestart() {
  memset(&out, 0, sizeof out);
  pending = false;
}

// {season, round, DriverStandings [{position, points, wins, Driver {..., familyName}, Constructors}]},
// or ConstructorStandings [{position, points, wins, Constructor {..., name}}].
void StandingsReader::onValue(const char* key, const char* v) {
  if (strcmp(key, "season") == 0) {
    out.season = static_cast<uint16_t>(atoi(v));
  } else if (strcmp(key, "round") == 0) {
    out.round = static_cast<uint16_t>(atoi(v));
  } else if (strcmp(key, "points") == 0) {
    points10 = static_cast<uint16_t>(atof(v) * 10 + 0.5);
    pending = true;
  } else if (pending && strcmp(key, teams ? "name" : "familyName") == 0 && out.count < MAX_STANDINGS) {
    copyText(out.row[out.count].name, teams ? shortTeamName(v) : v);
    out.row[out.count++].points10 = points10;
    pending = false;
  }
}
