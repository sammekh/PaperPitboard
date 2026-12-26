#include <math.h>
#include <string.h>

#include "Tracks.h"

const Track* trackByKey(int key) {
  for (int i = 0; key && i < TRACK_COUNT; i++)
    if (TRACKS[i].circuitKey == key) return &TRACKS[i];
  return nullptr;
}

const Track* trackById(const char* id) {
  for (int i = 0; i < TRACK_COUNT; i++)
    if (strcmp(TRACKS[i].circuitId, id) == 0) return &TRACKS[i];
  return nullptr;
}

const Point16* outlineOf(const Track* track) {
  if (track && track->outline) return track->outline;
  static Point16 oval[TRACK_POINTS];
  if (!oval[0].x) {
    for (int i = 0; i < TRACK_POINTS; i++) {
      const float a = 6.2831853f * i / TRACK_POINTS;
      oval[i] = {static_cast<int16_t>(TRACK_W / 2 + (TRACK_W / 2 - 10) * cosf(a) + 0.5f),
                 static_cast<int16_t>(TRACK_H / 2 + (TRACK_H / 2 - 10) * sinf(a) + 0.5f)};
    }
  }
  return oval;
}
