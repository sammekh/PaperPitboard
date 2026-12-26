#include "LapTable.h"

#include <string.h>

#include <algorithm>

bool LapTable::begin(int n, bool starts) {
  drivers = n < MAX_DRIVERS ? n : MAX_DRIVERS;
  memset(seen, 0, sizeof seen);
  memset(laps, 0, sizeof laps);
  timeOf = makeBuffer<uint32_t>(drivers * MAX_LAPS);
  startOf = starts ? makeBuffer<uint32_t>(drivers * MAX_LAPS) : nullptr;
  return timeOf && (!starts || startOf);
}

void LapTable::setTime(int d, int k, uint32_t ms) {
  if (d < 0 || d >= drivers || k < 0 || k >= MAX_LAPS) return;
  if (ms) time(d, k) = ms;
  if (k + 1 > seen[d]) seen[d] = static_cast<uint8_t>(k + 1);
}

void LapTable::setStart(int d, int k, uint32_t ms) {
  if (d < 0 || d >= drivers || k < 0 || k >= MAX_LAPS || !startOf) return;
  startOf[d * MAX_LAPS + k] = ms;
}

uint32_t LapTable::firstStart() const {
  uint32_t first = 0;
  for (int d = 0; d < drivers; d++)
    if (start(d, 0) && (!first || start(d, 0) < first)) first = start(d, 0);
  return first;
}

void LapTable::fillGaps(uint32_t raceStart) {
  for (int d = 0; d < drivers; d++) {
    laps[d] = 0;
    int64_t total = 0;
    const int64_t t0 = start(d, 0) ? start(d, 0) : raceStart;
    for (int k = 0; k < seen[d]; k++) {
      if (!time(d, k)) {
        int next = k + 1, missing = 1;
        int64_t known = 0;
        while (next < seen[d] && !start(d, next)) {
          if (time(d, next)) {
            known += time(d, next);
          } else {
            missing++;
          }
          next++;
        }
        if (next >= seen[d]) break;  // nothing after it: the car stopped here
        const int64_t from = start(d, k) ? start(d, k) : t0 + total;
        const int64_t gap = start(d, next) - from - known;
        if (!t0 || gap <= 0) break;
        for (int q = k; q < next; q++)
          if (!time(d, q)) time(d, q) = static_cast<uint32_t>(gap / missing);
      }
      total += time(d, k);
      laps[d] = static_cast<uint8_t>(k + 1);
    }
  }
}

int shortenStops(LapTable& t, Stop (&stops)[MAX_STOPS], RaceEvent* real, int reals) {
  constexpr uint32_t STOP = 6 * 60 * 1000;
  constexpr uint32_t KEEP = 3 * 60 * 1000;

  // The longest time without any car crossing the line, found without a sorted
  // list of all crossings (that would take 6 KB): from each crossing, look for the next one.
  int n = 0;
  uint32_t after = 0;  // stops before this are done
  for (int round = 0; round < MAX_STOPS; round++) {
    uint32_t from = after, to = 0;
    for (;;) {
      to = UINT32_MAX;
      for (int d = 0; d < t.drivers; d++) {
        uint32_t c = 0;
        for (int k = 0; k < t.laps[d]; k++) {
          c += t.time(d, k);
          if (c > from) {
            to = std::min(to, c);
            break;
          }
        }
      }
      if (to == UINT32_MAX || to - from >= STOP) break;
      from = to;
    }
    if (to == UINT32_MAX) break;
    after = from;

    // A lapped car or two may be let round in the middle of a stop: still the same one.
    Stop* last = n ? &stops[n - 1] : nullptr;
    const bool same = last && from >= last->to && from - last->to < 2 * 60 * 1000;
    const uint32_t keep = same ? 30 * 1000 : KEEP, cut = to - from - keep;
    for (int d = 0; d < t.drivers; d++) {
      uint32_t c = 0;
      for (int k = 0; k < t.laps[d]; k++) {
        c += t.time(d, k);
        if (c > from) {  // the lap that spans the stop
          t.time(d, k) -= cut;
          break;
        }
      }
    }
    const auto move = [&](uint32_t& e) {
      if (e > from + keep) e = e > from + keep + cut ? e - cut : from + keep;
    };
    for (int i = 0; i < reals; i++) {
      move(real[i].from);
      move(real[i].to);
    }
    if (same) {
      last->to = from + keep;
    } else {
      stops[n++] = {from, from + keep};
    }
  }
  return n;
}
