#include "RaceFetcher.h"

#include <CsvReader.h>
#include <IsoTime.h>
#include <JsonScanner.h>
#include <Text.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <new>

#include "FlagTimeline.h"
#include "LapTable.h"

namespace {

constexpr int MAX_STINTS = 160;

struct Stint {
  uint8_t driver, number, from, to;
  char tyre;
};

// What is known of a race while it loads.
struct Work {
  int count = 0;
  int number[MAX_DRIVERS];
  char code[MAX_DRIVERS][4], name[MAX_DRIVERS][22];
  LapTable laps;
  int64_t base = 0;        // LapTable's starts count from here, ms since 1970
  uint32_t raceStart = 0;  // on the same scale, 0 = unknown
  Stint stint[MAX_STINTS];
  int stints = 0;

  int indexOf(int num) const {
    for (int i = 0; i < count; i++)
      if (number[i] == num) return i;
    return -1;
  }
};

// "1:32.345", "58.1", "1:02:03.456" to ms
uint32_t lapMs(const char* t) {
  uint32_t s = 0, part = 0;
  for (; *t && *t != '.'; t++) {
    if (*t == ':') {
      s = (s + part) * 60;
      part = 0;
    } else if (*t >= '0' && *t <= '9') {
      part = part * 10 + (*t - '0');
    }
  }
  uint32_t ms = (s + part) * 1000;
  if (*t == '.')
    for (int k = 100; k && *++t >= '0' && *t <= '9'; k /= 10) ms += (*t - '0') * k;
  return ms;
}

bool present(const char* v) { return v[0] && strcmp(v, "None") != 0; }

// Jolpica-F1 names drivers by an id: its hash takes the place of the car number.
int idNumber(const char* id) {
  uint32_t h = 2166136261u;
  while (*id) h = (h ^ static_cast<uint8_t>(*id++)) * 16777619u;
  return static_cast<int>(h & 0x7FFFFFFF);
}

// ---------------------------------------------------------------- the list of races

const char* const LIST_COLUMNS[] = {"circuit_key", "location", "date_end", "is_cancelled", "session_key", "date_start"};

class OpenF1List : public CsvReader {
 public:
  OpenF1List(RaceList& out, int64_t now) : CsvReader(LIST_COLUMNS, 6), out(out), now(now) {}

 protected:
  void onRestart() override { out.count = 0; }
  void onRow(const char* const* v) override {
    if (out.count >= MAX_RACES || strcmp(v[3], "True") == 0) return;
    // OpenF1 opens a session to everybody half an hour after its end.
    if (now && isoToMs(v[2]) / 1000 + 45 * 60 > now) return;
    int y, m, d;
    if (sscanf(v[2], "%d-%d-%d", &y, &m, &d) != 3) return;
    RaceEntry& e = out.race[out.count++];
    e = {};
    e.key = atoi(v[4]);
    e.start = isoToMs(v[5]);
    e.year = static_cast<uint16_t>(y);
    e.month = static_cast<uint8_t>(m);
    e.day = static_cast<uint8_t>(d);
    e.track = trackByKey(atoi(v[0]));
    copyText(e.name, e.track ? e.track->name : v[1]);
  }

 private:
  RaceList& out;
  int64_t now;
};

class JolpicaList : public JsonScanner {
 public:
  explicit JolpicaList(RaceList& out) : out(out) {}

 protected:
  void onRestart() override { out.count = 0; }
  // A race: round, raceName, Circuit {circuitId, ...}, date, then (2022) the dates of its other sessions.
  void onValue(const char* key, const char* v) override {
    if (strcmp(key, "round") == 0) {
      round = atoi(v);
    } else if (strcmp(key, "raceName") == 0) {
      copyText(name, v);
    } else if (strcmp(key, "circuitId") == 0) {
      copyText(circuit, v);
    } else if (strcmp(key, "date") == 0 && round && out.count < MAX_RACES) {
      add(v);
      round = 0;
    }
  }

 private:
  void add(const char* date) {
    int y, m, d;
    if (sscanf(date, "%d-%d-%d", &y, &m, &d) != 3) return;
    RaceEntry& e = out.race[out.count++];
    e = {};
    e.key = y * 100 + round;
    e.year = static_cast<uint16_t>(y);
    e.month = static_cast<uint8_t>(m);
    e.day = static_cast<uint8_t>(d);
    e.track = trackById(circuit);
    if (char* gp = strstr(name, " Grand Prix")) *gp = '\0';
    // 2020 and 2021 had two races on some circuits.
    const char* shown = e.track ? e.track->name : name;
    if (strcmp(name, "Styrian") == 0) shown = "Styria";
    if (strcmp(name, "Sakhir") == 0 || strcmp(name, "70th Anniversary") == 0) shown = name;
    copyText(e.name, shown);
  }

  RaceList& out;
  int round = 0;
  char name[40] = "", circuit[24] = "";
};

// ---------------------------------------------------------------- a race from 2023 on: OpenF1

const char* const DRIVER_COLUMNS[] = {"driver_number", "name_acronym", "last_name"};
const char* const LAP_COLUMNS[] = {"driver_number", "lap_number", "lap_duration", "date_start"};
const char* const STINT_COLUMNS[] = {"driver_number", "stint_number", "lap_start", "lap_end", "compound"};

class DriverRows : public CsvReader {
 public:
  explicit DriverRows(Work& w) : CsvReader(DRIVER_COLUMNS, 3), w(w) {}

 protected:
  void onRestart() override { w.count = 0; }
  void onRow(const char* const* v) override {
    if (w.count >= MAX_DRIVERS || !v[0][0]) return;
    w.number[w.count] = atoi(v[0]);
    copyText(w.code[w.count], v[1][0] ? v[1] : v[0]);
    copyText(w.name[w.count], v[2]);
    w.count++;
  }

 private:
  Work& w;
};

class LapRows : public CsvReader {
 public:
  explicit LapRows(Work& w) : CsvReader(LAP_COLUMNS, 4), w(w) {}

 protected:
  void onRow(const char* const* v) override {
    const int d = w.indexOf(atoi(v[0])), k = atoi(v[1]) - 1;
    w.laps.setTime(d, k, present(v[2]) ? static_cast<uint32_t>(atof(v[2]) * 1000 + 0.5) : 0);
    if (!present(v[3])) return;
    const int64_t t = isoToMs(v[3]);
    if (!w.base) w.base = t - 6 * 3600 * 1000;
    if (t > w.base) w.laps.setStart(d, k, static_cast<uint32_t>(t - w.base));
  }

 private:
  Work& w;
};

class StintRows : public CsvReader {
 public:
  explicit StintRows(Work& w) : CsvReader(STINT_COLUMNS, 5), w(w) {}

 protected:
  void onRestart() override { w.stints = 0; }
  void onRow(const char* const* v) override {
    const int d = w.indexOf(atoi(v[0]));
    if (d < 0 || w.stints >= MAX_STINTS || !present(v[2])) return;
    static const char* const NAMES[] = {"SOFT", "MEDIUM", "HARD", "INTERMEDIATE", "WET"};
    char tyre = '?';
    for (int k = 0; k < 5; k++)
      if (strcmp(v[4], NAMES[k]) == 0) tyre = "SMHIW"[k];
    w.stint[w.stints++] = {static_cast<uint8_t>(d), static_cast<uint8_t>(atoi(v[1])), static_cast<uint8_t>(atoi(v[2])),
                           static_cast<uint8_t>(present(v[3]) ? atoi(v[3]) : 255), tyre};
  }

 private:
  Work& w;
};

Problem fromOpenF1(DataSource& source, Progress& progress, const RaceEntry& e, Work& w) {
  char path[64];
  progress.say("Loading drivers (1 of 4)");
  snprintf(path, sizeof path, "drivers?session_key=%d", e.key);
  DriverRows drivers(w);
  Problem p = source.get(path, drivers);
  if (p != Problem::None) return p;
  if (!w.count) return Problem::NoLapTimes;
  if (!w.laps.begin(w.count, true)) return Problem::OutOfMemory;

  progress.say("Loading lap times (2 of 4)");
  if (e.start) w.base = e.start - 6 * 3600 * 1000;
  snprintf(path, sizeof path, "laps?session_key=%d", e.key);
  LapRows laps(w);
  p = source.get(path, laps);
  if (p == Problem::NotFound) return Problem::NoLapTimes;
  if (p != Problem::None) return p;

  progress.say("Loading tyres (3 of 4)");
  snprintf(path, sizeof path, "stints?session_key=%d", e.key);
  StintRows stints(w);
  p = source.get(path, stints);
  if (p != Problem::None && p != Problem::NotFound) return p;

  w.raceStart = w.laps.firstStart();
  // Not recorded (Miami 2025): the planned start, plus the formation lap and the grid.
  if (!w.raceStart && e.start) w.raceStart = static_cast<uint32_t>(e.start + 210 * 1000 - w.base);
  w.laps.fillGaps(w.raceStart);
  return Problem::None;
}

// ---------------------------------------------------------------- a race before 2023: Jolpica-F1

class ResultScan : public JsonScanner {
 public:
  explicit ResultScan(Work& w) : w(w) {}

 protected:
  void onRestart() override { w.count = 0; }
  void onValue(const char* key, const char* v) override {
    if (strcmp(key, "driverId") == 0) {
      full = w.count >= MAX_DRIVERS;
      if (full) return;
      const int i = w.count++;
      w.number[i] = idNumber(v);
      w.name[i][0] = '\0';
      // Drivers who left before 2014 or so may have no code: the last name's first letters.
      const char* last = strrchr(v, '_');
      last = last ? last + 1 : v;
      memset(w.code[i], 0, sizeof w.code[i]);
      for (int k = 0; k < 3 && last[k]; k++) w.code[i][k] = last[k] >= 'a' && last[k] <= 'z' ? last[k] - 32 : last[k];
    } else if (!w.count || full) {
      return;
    } else if (strcmp(key, "code") == 0) {
      copyText(w.code[w.count - 1], v);
    } else if (strcmp(key, "familyName") == 0) {
      copyText(w.name[w.count - 1], v);
    }
  }

 private:
  Work& w;
  bool full = false;
};

// laps.json: Laps [{number, Timings [{driverId, position, time}]}]
class LapScan : public JsonScanner {
 public:
  explicit LapScan(Work& w) : w(w) {}
  int total = 0;

 protected:
  void onRestart() override {
    driver = -1;
    ms = 0;
  }
  void onValue(const char* key, const char* v) override {
    if (strcmp(key, "total") == 0) {
      total = atoi(v);
    } else if (strcmp(key, "number") == 0) {
      lap = atoi(v);
    } else if (strcmp(key, "driverId") == 0) {
      driver = w.indexOf(idNumber(v));
    } else if (strcmp(key, "time") == 0) {
      ms = lapMs(v);
    }
  }
  void onObjectEnd() override {
    if (driver >= 0 && ms) w.laps.setTime(driver, lap - 1, ms);
    driver = -1;
    ms = 0;
  }

 private:
  Work& w;
  int lap = 0, driver = -1;
  uint32_t ms = 0;
};

// pitstops.json: PitStops [{driverId, lap, stop, time, duration}]. A stop is kept as the stint it ended.
class StopScan : public JsonScanner {
 public:
  explicit StopScan(Work& w) : w(w), first(w.stints) {}
  int total = 0;

 protected:
  void onRestart() override {
    w.stints = first;
    lap = 0;
    driver = -1;
  }
  void onValue(const char* key, const char* v) override {
    if (strcmp(key, "total") == 0) {
      total = atoi(v);
    } else if (strcmp(key, "lap") == 0) {
      lap = atoi(v);
    } else if (strcmp(key, "driverId") == 0) {
      driver = w.indexOf(idNumber(v));
    }
  }
  void onObjectEnd() override {
    if (driver >= 0 && lap > 0 && w.stints < MAX_STINTS)
      w.stint[w.stints++] = {static_cast<uint8_t>(driver), 0, 0, static_cast<uint8_t>(lap), '?'};
    driver = -1;
    lap = 0;
  }

 private:
  Work& w;
  int first;
  int lap = 0, driver = -1;
};

// Two drivers with the same letters: another third one from the name.
void separateCodes(Work& w) {
  for (int i = 1; i < w.count; i++) {
    const char* extra = w.name[i] + strlen(w.name[i]);
    for (int k = 0; k < i; k++) {
      if (strcmp(w.code[i], w.code[k]) != 0) continue;
      if (extra <= w.name[i] + 3) break;
      w.code[i][2] = *--extra & 0x5F;
      k = -1;
    }
  }
}

// From stops to stints: in lap order for each driver, plus the one to the finish.
void stopsToStints(Work& w) {
  uint8_t done[MAX_DRIVERS] = {}, number[MAX_DRIVERS] = {};
  for (int k = 0; k < w.stints; k++) {
    Stint& s = w.stint[k];
    s.number = ++number[s.driver];
    s.from = done[s.driver] + 1;
    done[s.driver] = s.to;
  }
  for (int i = 0; w.stints && i < w.count && w.stints < MAX_STINTS; i++) {
    if (done[i] >= w.laps.laps[i]) continue;
    w.stint[w.stints++] = {static_cast<uint8_t>(i), ++number[i], static_cast<uint8_t>(done[i] + 1), 255, '?'};
  }
}

Problem fromJolpica(DataSource& source, Progress& progress, const RaceEntry& e, Work& w) {
  const int year = e.key / 100, round = e.key % 100;
  char path[64], what[48];
  progress.say("Loading drivers");
  snprintf(path, sizeof path, "%d/%d/results.json?limit=40", year, round);
  ResultScan results(w);
  Problem p = source.get(path, results);
  if (p != Problem::None) return p;
  if (!w.count) return Problem::NoLapTimes;
  separateCodes(w);
  if (!w.laps.begin(w.count, false)) return Problem::OutOfMemory;

  // It sends at most 100 lap times at once: 10 to 17 requests for a race.
  int total = 0;
  for (int from = 0; from == 0 || from < total; from += 100) {
    snprintf(what, sizeof what, from ? "Loading lap times (%d of %d)" : "Loading lap times", from / 100 + 1,
             (total + 99) / 100);
    progress.say(what);
    snprintf(path, sizeof path, "%d/%d/laps.json?limit=100&offset=%d", year, round, from);
    LapScan laps(w);
    p = source.get(path, laps);
    if (p != Problem::None) return p;
    total = laps.total;
    if (total > MAX_DRIVERS * MAX_LAPS) return Problem::BadAnswer;
  }
  for (int i = 0; i < w.count; i++) w.laps.laps[i] = w.laps.seen[i];
  if (year < FIRST_STOPS_YEAR) return Problem::None;

  progress.say("Loading pit stops");
  total = 0;
  for (int from = 0; from == 0 || (from < total && from < 300); from += 100) {
    snprintf(path, sizeof path, "%d/%d/pitstops.json?limit=100&offset=%d", year, round, from);
    StopScan stops(w);
    p = source.get(path, stops);
    if (p == Problem::Cancelled) return p;
    if (p != Problem::None) {
      w.stints = 0;  // the race can be shown without them
      return Problem::None;
    }
    total = stops.total;
  }
  stopsToStints(w);
  return Problem::None;
}

// ---------------------------------------------------------------- putting it together

// Long stops made short, and the flags of a race before 2023.
Problem stopsAndFlags(const RaceEntry& e, Work& w, Race& out) {
  int n = 0;
  const RaceEvent* real = flagsOf(e.key, n);
  if (real) {
    out.event = makeBuffer<RaceEvent>(n);
    if (!out.event) return Problem::OutOfMemory;
    memcpy(out.event.get(), real, n * sizeof *real);
    out.events = static_cast<uint8_t>(n);
    out.flagsKnown = true;
  }
  Stop stops[MAX_STOPS];
  const int found = shortenStops(w.laps, stops, out.event.get(), real ? n : 0);
  if (!real && found) {
    out.event = makeBuffer<RaceEvent>(found);
    if (!out.event) return Problem::OutOfMemory;
    for (int i = 0; i < found; i++) out.event[i] = {stops[i].from, stops[i].to, Flag::Red};
    out.events = static_cast<uint8_t>(found);
  }
  return Problem::None;
}

void writeStints(const Work& w, int i, Driver& d) {  // in order, as "M18H40"
  int len = 0;
  for (int number = 1; number < 12; number++)
    for (int k = 0; k < w.stints; k++) {
      const Stint& s = w.stint[k];
      if (s.driver != i || s.number != number) continue;
      const int n = std::min<int>(s.to, d.laps) - s.from + 1;
      if (n > 0 && len < static_cast<int>(sizeof d.stints) - 6)
        len += snprintf(d.stints + len, sizeof d.stints - len, "%c%d", s.tyre, n);
    }
  if (!len) snprintf(d.stints, sizeof d.stints, "?%d", d.laps);
}

}  // namespace

Problem RaceFetcher::fetchList(int year, int64_t now, RaceList& out) {
  out.year = static_cast<uint16_t>(year);
  out.count = 0;
  char path[64];
  Problem p;
  if (year < FIRST_OPENF1_YEAR) {
    snprintf(path, sizeof path, "%d.json?limit=40", year);
    JolpicaList list(out);
    p = jolpica.get(path, list);
  } else {
    snprintf(path, sizeof path, "sessions?year=%d&session_name=Race", year);
    OpenF1List list(out, now);
    p = openF1.get(path, list);
    if (p == Problem::NotFound) p = Problem::NoRaces;
  }
  if (p == Problem::None && !out.count) p = Problem::NoRaces;
  if (p != Problem::None) out.count = 0;
  return p;
}

Problem RaceFetcher::fetchRace(const RaceEntry& e, Race& out) {
  const bool full = e.year >= FIRST_OPENF1_YEAR;
  std::unique_ptr<Work> work(new (std::nothrow) Work);
  if (!work) return Problem::OutOfMemory;
  Work& w = *work;
  out.entry = e;
  Problem p = full ? fromOpenF1(openF1, progress, e, w) : fromJolpica(jolpica, progress, e, w);
  if (p == Problem::None && !full) p = stopsAndFlags(e, w, out);
  if (p != Problem::None) return p;

  // Finishing order: by laps, then time. Now and then OpenF1 gives several cars the
  // same finish (Italy 2023): then the time one lap before decides.
  uint8_t order[MAX_DRIVERS];
  uint32_t total[MAX_DRIVERS], before[MAX_DRIVERS];
  int m = 0, lines = 0;
  for (int i = 0; i < w.count; i++) {
    total[i] = 0;
    for (int k = 0; k < w.laps.laps[i]; k++) total[i] += w.laps.time(i, k);
    if (!w.laps.laps[i]) continue;
    before[i] = total[i] - w.laps.time(i, w.laps.laps[i] - 1);
    order[m++] = static_cast<uint8_t>(i);
    lines += w.laps.laps[i] + 1;
  }
  if (!m) return Problem::NoLapTimes;
  std::sort(order, order + m, [&](int a, int b) {
    if (w.laps.laps[a] != w.laps.laps[b]) return w.laps.laps[a] > w.laps.laps[b];
    if (total[a] != total[b]) return total[a] < total[b];
    return before[a] != before[b] ? before[a] < before[b] : a < b;
  });
  const uint32_t winnerStart = w.laps.start(order[0], 0) ? w.laps.start(order[0], 0) : w.raceStart;
  const int64_t t0 = winnerStart ? w.base + winnerStart : 0;
  w.laps.dropStarts();

  out.driver = makeBuffer<Driver>(m);
  out.lines = makeBuffer<uint32_t>(lines);
  if (!out.driver || !out.lines) return Problem::OutOfMemory;
  uint32_t* line = out.lines.get();
  for (int j = 0; j < m; j++) {
    const int i = order[j];
    Driver& d = out.driver[j];
    copyText(d.code, w.code[i]);
    copyText(d.name, w.name[i]);
    d.laps = w.laps.laps[i];
    d.line = line;
    uint32_t t = 0;
    *line++ = 0;
    for (int k = 0; k < d.laps; k++) {
      t += w.laps.time(i, k);
      *line++ = t;
    }
    writeStints(w, i, d);
  }
  out.drivers = static_cast<uint8_t>(m);
  out.laps = out.driver[0].laps;
  out.stopsKnown = w.stints > 0;
  out.tyresKnown = full && w.stints > 0;
  work.reset();  // room for the next request

  if (full && t0) {
    progress.say("Loading safety cars (4 of 4)");
    std::unique_ptr<FlagTimeline> flags(new (std::nothrow) FlagTimeline(t0, out.driver[0].line, out.laps));
    if (!flags) return Problem::OutOfMemory;
    char path[64];
    snprintf(path, sizeof path, "race_control?session_key=%d", e.key);
    p = openF1.get(path, *flags);
    if (p == Problem::Cancelled) return p;
    if (p == Problem::None) {  // else the race can be shown without them
      flags->close();
      out.event = makeBuffer<RaceEvent>(flags->events);
      if (out.event) memcpy(out.event.get(), flags->event, flags->events * sizeof(RaceEvent));
      out.events = out.event ? static_cast<uint8_t>(flags->events) : 0;
      out.flagsKnown = true;
    }
  }

  return Problem::None;
}
