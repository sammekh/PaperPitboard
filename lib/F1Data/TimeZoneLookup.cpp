#include <string.h>

#include "TimeZones.h"

int timeZoneIndex(const char* name) {
  int lo = 0, hi = TIME_ZONE_COUNT - 1;
  while (lo <= hi) {
    const int mid = (lo + hi) / 2;
    const int c = strcmp(name, TIME_ZONES[mid].name);
    if (c == 0) return mid;
    if (c < 0) {
      hi = mid - 1;
    } else {
      lo = mid + 1;
    }
  }
  return -1;
}
