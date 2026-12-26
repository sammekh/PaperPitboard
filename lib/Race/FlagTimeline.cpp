#include "FlagTimeline.h"

#include <IsoTime.h>
#include <Text.h>
#include <stdlib.h>
#include <string.h>

static const char* const COLUMNS[] = {"date", "flag", "message", "sector"};
static constexpr int64_t SILENCE = 4 * 60 * 1000;

FlagTimeline::FlagTimeline(int64_t t0, const uint32_t* lines, int laps)
    : CsvReader(COLUMNS, 4), t0(t0), lines(lines), laps(laps) {
  clear();
}

void FlagTimeline::clear() {
  events = yellows = 0;
  open[0] = open[1] = open[2] = yellowFrom = -1;
  sectors = 0;
}

uint32_t FlagTimeline::lapEndAfter(int64_t t) const {
  for (int k = 0; k <= laps; k++)
    if (lines[k] > t) return lines[k];
  return lines[laps];
}

void FlagTimeline::begin(Flag f, int64_t t) {
  if (open[static_cast<int>(f)] < 0) open[static_cast<int>(f)] = t;
}

void FlagTimeline::end(Flag f, uint32_t t) {
  int64_t& from = open[static_cast<int>(f)];
  if (from < 0 || events >= MAX_EVENTS) return;
  event[events++] = {static_cast<uint32_t>(from), t, f};
  from = -1;
}

void FlagTimeline::yellowEnd(int64_t t) {
  // Now and then the "clear" is missing (Azerbaijan 2023): after four silent
  // minutes, the period ended soon after its last message.
  if (t - yellowLast > SILENCE) t = yellowLast + 30 * 1000;
  if (yellows < MAX_YELLOWS) {
    yellowSpan[yellows][0] = static_cast<uint32_t>(yellowFrom);
    yellowSpan[yellows++][1] = static_cast<uint32_t>(t);
  }
  yellowFrom = -1;
  sectors = 0;
}

void FlagTimeline::yellow(uint64_t on, uint64_t off, int64_t t) {
  if (yellowFrom >= 0 && t - yellowLast > SILENCE) yellowEnd(t);
  const uint64_t before = sectors;
  sectors = (before | on) & ~off;
  if (sectors && yellowFrom < 0) yellowFrom = t;
  if (before && !sectors) yellowEnd(t);
  yellowLast = t;
}

void FlagTimeline::onRow(const char* const* v) {
  const int64_t t = isoToMs(v[0]) - t0;
  if (t < 0) return;
  const char* flag = v[1];
  if (t <= lines[laps]) {
    const int sector = atoi(v[3]);
    const uint64_t bit = sector > 0 && sector < 64 ? 1ULL << sector : 0;
    if (strcmp(flag, "YELLOW") == 0 || strcmp(flag, "DOUBLE YELLOW") == 0) {
      yellow(bit, 0, t);
    } else if (strcmp(flag, "CLEAR") == 0) {
      yellow(0, bit ? bit : ~0ULL, t);
    } else if (strcmp(flag, "GREEN") == 0) {
      yellow(0, ~0ULL, t);
    }
  }
  char m[96];
  copyText(m, v[2]);
  for (char* p = m; *p; p++)
    if (*p >= 'a' && *p <= 'z') *p -= 32;
  if (strstr(m, "VSC DEPLOYED") || strstr(m, "VIRTUAL SAFETY CAR DEPLOYED")) {
    begin(Flag::Virtual, t);
  } else if (strstr(m, "VSC ENDING") || strstr(m, "VIRTUAL SAFETY CAR ENDING")) {
    end(Flag::Virtual, static_cast<uint32_t>(t));
  } else if (strstr(m, "SAFETY CAR DEPLOYED")) {
    begin(Flag::SafetyCar, t);
  } else if (strstr(m, "SAFETY CAR IN THIS LAP")) {
    end(Flag::SafetyCar, lapEndAfter(t));
  } else if (strcmp(flag, "RED") == 0 || strncmp(m, "RED FLAG", 8) == 0) {
    begin(Flag::Red, t);
  } else if (strstr(m, "RESUME") || strstr(m, "GREEN LIGHT") || strstr(m, "STANDING START")) {
    end(Flag::Red, static_cast<uint32_t>(t));
  }
}

void FlagTimeline::close() {
  for (const Flag f : {Flag::SafetyCar, Flag::Virtual, Flag::Red})
    if (open[static_cast<int>(f)] >= 0) end(f, lapEndAfter(open[static_cast<int>(f)]));
  yellow(0, ~0ULL, lines[laps]);  // still out at the finish

  // Yellow flags where no safety car or red flag says more, and long enough to be seen.
  const int others = events;
  for (int i = 0; i < yellows; i++) {
    uint32_t from = yellowSpan[i][0];
    const uint32_t to = yellowSpan[i][1];
    while (from < to) {
      uint32_t until = to, next = to;
      for (int k = 0; k < others; k++) {  // the first event that covers part of from..to
        const RaceEvent& e = event[k];
        if (e.to <= from || e.from >= to || e.from >= until) continue;
        until = e.from > from ? e.from : from;
        next = e.to;
      }
      if (until >= from + 5000 && events < MAX_EVENTS) event[events++] = {from, until, Flag::Yellow};
      from = next;
    }
  }
}
