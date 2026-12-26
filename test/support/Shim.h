#pragma once

// Included before everything in the PC build: what the device's C library has
// and some PCs' don't.
#if defined(_WIN32) && defined(__cplusplus)
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

inline struct tm* gmtime_r(const time_t* t, struct tm* out) { return gmtime_s(out, t) == 0 ? out : nullptr; }
inline int setenv(const char* name, const char* value, int) { return _putenv_s(name, value); }

// Windows knows only American summer time rules, so the tests' two time zones
// (UTC and Central European Time) are worked out here.
inline bool centralEurope() {
  const char* z = getenv("TZ");
  if (!z || strncmp(z, "UTC", 3) == 0) return false;
  if (strncmp(z, "CET", 3) == 0) return true;
  fprintf(stderr, "test/support/Shim.h doesn't know the time zone %s on Windows\n", z);
  exit(1);
}
inline time_t lastSundayAt1(int year, int month) {  // UTC
  struct tm t = {};
  t.tm_year = year - 1900;
  t.tm_mon = month - 1;
  t.tm_mday = 31;  // March and October
  t.tm_hour = 1;
  time_t s = _mkgmtime(&t);
  struct tm d;
  gmtime_s(&d, &s);
  return s - d.tm_wday * 86400;
}
inline int utcOffset(time_t t) {
  if (!centralEurope()) return 0;
  struct tm d;
  gmtime_s(&d, &t);
  const int y = d.tm_year + 1900;
  return t >= lastSundayAt1(y, 3) && t < lastSundayAt1(y, 10) ? 7200 : 3600;
}
inline struct tm* localtime_r(const time_t* t, struct tm* out) {
  const time_t shifted = *t + utcOffset(*t);
  return gmtime_r(&shifted, out);
}
inline time_t localToTime(struct tm* t) {
  struct tm copy = *t;
  const time_t asUtc = _mkgmtime(&copy);
  const time_t s = asUtc - utcOffset(asUtc - 3600);
  localtime_r(&s, t);
  return s;
}
#define mktime localToTime
#define tzset() ((void)0)
#endif
