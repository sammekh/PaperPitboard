#include "Playback.h"

#include <string.h>

#include <algorithm>

void Playback::open(const Race* race) {
  r = race;
  raceEnd = length = 0;
  followed = -1;
  paused = false;
  toStart();
  if (!r) return;
  raceEnd = UINT32_MAX;
  for (int i = 0; i < r->drivers; i++) {
    if (r->driver[i].laps == r->laps) raceEnd = std::min(raceEnd, finish(i));
    length = std::max(length, finish(i));
  }
}

float Playback::progress(int i, uint32_t at) const {
  const Driver& d = r->driver[i];
  if (!d.laps) return 0;
  if (at >= d.line[d.laps]) return d.laps;
  const int a = static_cast<int>(std::upper_bound(d.line, d.line + d.laps + 1, at) - d.line) - 1;
  return a + static_cast<float>(at - d.line[a]) / static_cast<float>(d.line[a + 1] - d.line[a]);
}

uint32_t Playback::when(int i, float p) const {
  const Driver& d = r->driver[i];
  const int k = std::clamp(static_cast<int>(p), 0, d.laps - 1);
  return d.line[k] + static_cast<uint32_t>((p - k) * (d.line[k + 1] - d.line[k]));
}

int Playback::standings(Car (&cars)[MAX_DRIVERS]) const {
  const int n = r->drivers;
  for (int i = 0; i < n; i++) {
    const uint32_t end = finish(i);
    cars[i] = {i, progress(i, t), t > end && end < raceEnd, t >= end && end >= raceEnd, end};
  }
  std::sort(cars, cars + n, [](const Car& a, const Car& b) {
    if (a.out != b.out) return b.out;
    if (a.progress != b.progress) return a.progress > b.progress;
    return a.end != b.end ? a.end < b.end : a.driver < b.driver;
  });
  return n;
}

const RaceEvent* Playback::event() const {
  const RaceEvent* now = nullptr;
  for (int k = 0; r && options.flags && k < r->events; k++)
    if (t >= r->event[k].from && t < r->event[k].to) now = &r->event[k];
  return now;
}

char Playback::tyreOn(const char* s, int lap) {
  char last = '?';
  int n = 0;
  while (*s) {
    last = *s++;
    char* end;
    n += static_cast<int>(strtol(s, &end, 10));
    s = end;
    if (lap <= n) break;
  }
  return last;
}

// ---------------------------------------------------------------- playing

bool Playback::advance(uint32_t realMs) {
  if (!r || paused) return false;
  t = std::min(t + realMs * options.speed, length);
  paused = done();
  return true;
}

void Playback::lap(int dir) {
  if (!r) return;
  const uint32_t* line = r->driver[0].line;
  const int n = r->driver[0].laps;
  if (dir > 0) {
    uint32_t next = line[n];
    for (int k = n; k >= 0; k--)
      if (line[k] > t + 100) next = line[k];
    t = next;
  } else {
    uint32_t last = 0;
    for (int k = 0; k <= n; k++)
      if (line[k] + 6000 < t) last = line[k];
    t = last;
  }
}

// ---------------------------------------------------------------- the driver picked

// The first step down from "none picked" is second place, as the leader is marked anyway.
void Playback::follow(int dir) {
  if (!r) return;
  Car cars[MAX_DRIVERS];
  int n = standings(cars), at = 0;
  for (int k = 0; k < n; k++)
    if (cars[k].driver == followed) at = k;
  while (n > 1 && cars[n - 1].out) n--;   // retired cars sort last: not on the track, so skipped
  if (at >= n) at = dir > 0 ? n - 1 : 0;  // the picked car has retired
  followed = cars[(at + dir + n) % n].driver;
}

void Playback::followFinisher(int dir) {
  if (r) followed = (chartDriver() + dir + r->drivers) % r->drivers;
}
