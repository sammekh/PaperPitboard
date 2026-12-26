#pragma once

struct TimeZone {
  const char* name;  // "Europe/Berlin"
  const char* rule;  // POSIX: "CET-1CEST,M3.5.0,M10.5.0/3"
  bool listed;       // false: an old name, only for looking up
};

extern const TimeZone TIME_ZONES[];  // sorted by name
extern const int TIME_ZONE_COUNT;

int timeZoneIndex(const char* name);  // -1: not known
